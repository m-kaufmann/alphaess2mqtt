"""Loopback-only fake Modbus server: no device or broker connections."""
import os
import socket
import struct
import subprocess
import threading
import time
import unittest

PROBE = os.environ["ALPHAESS_TCP_PROBE"]


class TransportTests(unittest.TestCase):
    def exchange(self, response, timeout=1000, pause=0, fragments=False, fragment_pause=0.002):
        captured = []
        errors = []
        with socket.socket() as listener:
            listener.bind(("127.0.0.1", 0))
            listener.listen(1)
            listener.settimeout(3)
            port = listener.getsockname()[1]

            def serve():
                try:
                    with listener.accept()[0] as client:
                        client.settimeout(3)
                        request = b""
                        while len(request) < 12:
                            part = client.recv(12 - len(request))
                            if not part:
                                break
                            request += part
                        captured.append(request)
                        time.sleep(pause)
                        chunks = [bytes([v]) for v in response] if fragments else [response]
                        for chunk in chunks:
                            try:
                                client.sendall(chunk)
                            except (BrokenPipeError, ConnectionResetError):
                                break
                            if fragments:
                                time.sleep(fragment_pause)
                except Exception as error:
                    errors.append(error)

            server = threading.Thread(target=serve)
            server.start()
            process = subprocess.run([PROBE, str(port), str(timeout)], text=True,
                                     capture_output=True, check=True, timeout=4)
            server.join(4)
            self.assertFalse(server.is_alive())
        self.assertFalse(errors)
        self.assertEqual(captured, [bytes.fromhex("123400000006550300220003")])
        values = [int(v) for v in process.stdout.split()]
        # Measure inside the C++ transport, excluding ASan process startup.
        elapsed = values.pop() / 1000
        return values, elapsed

    @staticmethod
    def normal():
        return bytes.fromhex("123400000009550306") + struct.pack(">HHH", 65535, 32768, 42)

    def test_fragmented_reply(self):
        result, _ = self.exchange(self.normal(), fragments=True)
        self.assertEqual(result, [0, 65535, 42, 0])

    def test_wrong_transaction(self):
        result, _ = self.exchange(b"\x99" + self.normal()[1:])
        self.assertEqual(result[0], 6)

    def test_exception(self):
        result, _ = self.exchange(bytes.fromhex("123400000003558302"))
        self.assertEqual(result, [7, 0, 0, 2])

    def test_truncated_reply(self):
        result, _ = self.exchange(self.normal()[:-1])
        self.assertEqual(result[0], 5)

    def test_absolute_deadline(self):
        result, elapsed = self.exchange(self.normal(), timeout=80, pause=0.3)
        self.assertEqual(result[0], 4)
        self.assertLess(elapsed, 0.25)

    def test_trickle_does_not_restart_budget(self):
        result, elapsed = self.exchange(self.normal(), timeout=80, fragments=True,
                                        fragment_pause=0.03)
        self.assertEqual(result[0], 4)
        self.assertLess(elapsed, 0.25)


if __name__ == "__main__":
    unittest.main()
