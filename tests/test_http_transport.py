"""Loopback-only HTTP fixture: the same transport as the ESP; never a device."""
import os
import socket
import subprocess
import threading
import time
import unittest

PROBE = os.environ["ALPHAESS_HTTP_PROBE"]


class HttpTests(unittest.TestCase):
    def exchange(self, reply, budget=1000, delay=0, trickle=0):
        captured = []
        with socket.socket() as listener:
            listener.bind(("127.0.0.1", 0))
            listener.listen(1)
            listener.settimeout(4)

            def serve():
                with listener.accept()[0] as client:
                    client.settimeout(3)
                    request = b""
                    while b"\r\n\r\n" not in request:
                        request += client.recv(1024)
                    captured.append(request)
                    time.sleep(delay)
                    chunks = [bytes([v]) for v in reply] if trickle else [reply]
                    for chunk in chunks:
                        try:
                            client.sendall(chunk)
                        except (BrokenPipeError, ConnectionResetError):
                            break
                        if trickle:
                            time.sleep(trickle)

            thread = threading.Thread(target=serve)
            thread.start()
            process = subprocess.run([PROBE, str(listener.getsockname()[1]), str(budget)],
                                     text=True, capture_output=True, check=True, timeout=5)
            thread.join(4)
            self.assertFalse(thread.is_alive())
        self.assertEqual(len(captured), 1)
        self.assertTrue(captured[0].startswith(b"GET /data.jsn HTTP/1.0\r\n"))
        self.assertIn(b"Connection: close\r\n", captured[0])
        header, body = process.stdout.split("\n", 1)
        return [int(n) for n in header.split()], body

    def test_normal_fragmented_and_close_delimited(self):
        for reply, trickle in [(b"HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\n{}", 0),
                               (b"HTTP/1.0 200 OK\r\n\r\n{}", 0),
                               (b"HTTP/1.1 200 OK\r\ncontent-length: 2\r\n\r\n{}", .001)]:
            with self.subTest(reply=reply):
                state, body = self.exchange(reply, trickle=trickle)
                self.assertEqual(state[:2], [0, 200])
                self.assertEqual(body, "{}")

    def test_status_encoding_and_bad_framing(self):
        for reply in [b"HTTP/1.1 302 Moved\r\nLocation: http://elsewhere/\r\n\r\n",
                      b"HTTP/1.1 500 Error\r\nContent-Length: 2\r\n\r\n{}",
                      b"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n0\r\n\r\n",
                      b"HTTP/1.1 200 OK\r\nContent-Encoding: gzip\r\n\r\n{}",
                      b"HTTP/1.1 200 OK\r\nContent-Length: 4\r\n\r\n{}",
                      b"HTTP/1.1 200 OK\r\nContent-Length: 2\r\nContent-Length: 2\r\n\r\n{}",
                      b"HTTP/1.1 200 OK\r\nContent-Length: 9000\r\n\r\n{}",
                      b"HTTP/1.1 200 OK\r\nContent-Length: -2\r\n\r\n{}",
                      b"HTTP/1.1 200 OK\r\nContent-Length: 0\r\n\r\n",
                      b"HTTP/1.1 200 OK\r\n\r\n" + b"x" * 8193,
                      b"HTTP/1.1 200 OK\r\nX-Test: " + b"x" * 4096 + b"\r\n\r\n{}"]:
            with self.subTest(reply=reply[:100]):
                state, body = self.exchange(reply)
                self.assertNotEqual(state[0], 0)
                self.assertEqual(body, "")

    def test_deadline_including_trickle(self):
        for delay, trickle in [(.2, 0), (0, .02)]:
            state, _ = self.exchange(b"HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\n{}", budget=70,
                                     delay=delay, trickle=trickle)
            self.assertEqual(state[0], 4)
            self.assertLess(state[2], 250)


if __name__ == "__main__":
    unittest.main()
