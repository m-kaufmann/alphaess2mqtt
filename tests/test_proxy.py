"""The actual portable ESP proxy engine, exercised only on loopback sockets."""
import os
import select
import socket
import struct
import subprocess
import threading
import time
import unittest

PROBE = os.environ["ALPHAESS_PROXY_PROBE"]


def receive(client, count):
    data = b""
    while len(data) < count:
        part = client.recv(count-len(data))
        if not part:
            raise EOFError()
        data += part
    return data


def reply(client):
    header = receive(client, 7)
    body = receive(client, struct.unpack(">H", header[4:6])[0]-1)
    return header+body


def request(tid=123, address=0x22, quantity=1, unit=85, function=3):
    return struct.pack(">HHHBBHH", tid, 0, 6, unit, function, address, quantity)


class Upstream:
    def __init__(self):
        self.listener = socket.socket()
        self.listener.bind(("127.0.0.1", 0))
        self.listener.listen(4)
        self.listener.settimeout(.1)
        self.port = self.listener.getsockname()[1]
        self.requests = []
        self.sockets = []
        self.threads = []
        self.active = self.maximum = self.connections = 0
        self.delay = 0
        self.mode = "normal"
        self.close_each = False
        self.running = True
        self.thread = threading.Thread(target=self.accept)
        self.thread.start()

    def accept(self):
        while self.running:
            try:
                client = self.listener.accept()[0]
            except socket.timeout:
                continue
            except OSError:
                return
            client.settimeout(3)
            self.sockets.append(client)
            self.connections += 1
            self.active += 1
            self.maximum = max(self.maximum, self.active)
            thread = threading.Thread(target=self.serve, args=(client,))
            self.threads.append(thread)
            thread.start()

    def serve(self, client):
        try:
            with client:
                while self.running:
                    frame = reply(client)
                    self.requests.append(frame)
                    tid, _, _, unit, fc, address, quantity = struct.unpack(">HHHBBHH", frame)
                    if fc != 3 or unit != 85:
                        raise AssertionError("Non-read-only upstream request")
                    mode = self.mode
                    time.sleep(self.delay)
                    if mode == "exception":
                        response = struct.pack(">HHHBBB", tid, 0, 3, unit, 0x83, 2)
                    else:
                        words = [(address+i) & 0xffff for i in range(quantity)]
                        if address == 0x22:
                            words[0] = 0xffff
                        response = struct.pack(">HHHBBB", tid if mode != "wrong_tid" else tid+1, 0, 3+quantity*2, unit, 3, quantity*2)
                        response += struct.pack(">"+"H"*quantity, *words)
                    if mode == "truncated":
                        client.sendall(response[:-1])
                        break
                    chunks = [bytes([v]) for v in response] if mode == "fragmented" else [response]
                    for chunk in chunks:
                        client.sendall(chunk)
                    if self.close_each:
                        break
        except (EOFError, OSError):
            pass
        finally:
            self.active -= 1

    def close(self):
        self.running = False
        self.listener.close()
        for client in self.sockets:
            try:
                client.shutdown(socket.SHUT_RDWR)
            except OSError:
                pass
        self.thread.join(3)
        for thread in self.threads:
            thread.join(3)


class ProxyTests(unittest.TestCase):
    def setUp(self):
        self.upstream = Upstream()
        self.process = None

    def start(self, allowed="127.0.0.1", internal=False):
        with socket.socket() as temporary:
            temporary.bind(("127.0.0.1", 0))
            self.port = temporary.getsockname()[1]
        self.process = subprocess.Popen([PROBE, str(self.upstream.port), str(self.port), allowed,
                                         "internal" if internal else "external"], stdin=subprocess.PIPE,
                                        stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, bufsize=1)
        self.assertTrue(select.select([self.process.stdout], [], [], 4)[0], "Proxy startup timed out")
        self.assertEqual(self.process.stdout.readline().strip(), "READY")

    def client(self, after_restart=False):
        deadline = time.monotonic()+.5
        while True:
            try:
                result = socket.create_connection(("127.0.0.1", self.port), timeout=3)
                result.settimeout(4)
                return result
            except ConnectionRefusedError:
                if not after_restart or time.monotonic() >= deadline:
                    raise
                time.sleep(.005)

    def exchange(self, frame):
        with self.client() as client:
            client.sendall(frame)
            return reply(client)

    def tearDown(self):
        if self.process:
            self.process.stdin.write("q")
            self.process.stdin.flush()
            out, errors = self.process.communicate(timeout=4)
            self.assertEqual(self.process.returncode, 0, errors)
            self.assertNotIn("Sanitizer", errors)
            self.assertIn("STATS", out)
        self.upstream.close()

    def test_short_connections_and_raw_words(self):
        self.start()
        for tid in range(10):
            answer = self.exchange(request(tid))
            self.assertEqual(answer, struct.pack(">HHHBBBH", tid, 0, 5, 85, 3, 2, 0xffff))
        self.assertEqual(self.upstream.connections, 1)

    def test_fragmented_and_pipelined_frames(self):
        self.upstream.mode = "fragmented"
        self.start()
        with self.client() as client:
            for byte in request(1):
                client.sendall(bytes([byte]))
                time.sleep(.002)
            self.assertEqual(reply(client)[:2], b"\x00\x01")
            client.sendall(request(2)+request(3, 0x40))
            self.assertEqual(reply(client)[:2], b"\x00\x02")
            self.assertEqual(reply(client)[:2], b"\x00\x03")

    def test_parallel_same_client_tid_and_internal_reads(self):
        self.upstream.delay = .02
        self.start(internal=True)
        with self.client() as first, self.client() as second:
            for _ in range(10):
                first.sendall(request(77, 0x30))
                second.sendall(request(77, 0x40))
                self.assertEqual(reply(first)[-2:], b"\x00\x30")
                self.assertEqual(reply(second)[-2:], b"\x00\x40")
        self.assertEqual(self.upstream.maximum, 1)
        tids = [struct.unpack(">H", frame[:2])[0] for frame in self.upstream.requests]
        self.assertEqual(len(tids), len(set(tids)))
        self.assertGreaterEqual(sum(frame[8:10] == b"\x00\x21" for frame in self.upstream.requests), 3)

    def test_all_write_and_mixed_functions_blocked(self):
        self.start()
        for fc in (5, 6, 15, 16, 22, 23, 4, 8, 0x83):
            self.assertEqual(self.exchange(request(function=fc))[-2:], bytes([fc | 0x80, 1]))
        # Structurally valid FC16 and mixed FC23 requests must also stop locally.
        for pdu in (b"\x10"+struct.pack(">HHB", 0x100, 1, 2)+b"\x12\x34",
                    b"\x17"+struct.pack(">HHHHB", 0x22, 1, 0x100, 1, 2)+b"\x12\x34"):
            frame=struct.pack(">HHHB", 77, 0, len(pdu)+1, 85)+pdu
            self.assertEqual(self.exchange(frame)[-2:], bytes([pdu[0] | 0x80, 1]))
        self.assertEqual(self.upstream.requests, [])

    def test_quantity_unit_and_maximum_frame(self):
        self.start()
        for frame, code in ((request(quantity=0), 3), (request(quantity=126), 3),
                            (request(address=65535, quantity=2), 3), (request(unit=1), 0x0b)):
            self.assertEqual(self.exchange(frame)[-1], code)
        self.assertEqual(self.upstream.requests, [])
        self.assertEqual(len(self.exchange(request(quantity=125))), 259)

    def test_bad_header_and_partial_frame_deadline(self):
        self.start()
        for frame in (b"\x00\x01\x00\x01\x00\x06\x55", b"\x00\x01\x00\x00\xff\xff\x55"):
            with self.client() as client:
                client.sendall(frame)
                self.assertEqual(client.recv(1), b"")
        with self.client() as client:
            client.sendall(request()[:9])
            started = time.monotonic()
            self.assertEqual(client.recv(1), b"")
            self.assertLess(time.monotonic()-started, 1.5)
        self.assertEqual(self.upstream.requests, [])

    def test_client_limit_and_address_filter(self):
        self.start()
        with self.client() as first, self.client() as second:
            first.sendall(request()[:1])
            second.sendall(request()[:1])
            with self.client() as third:
                self.assertEqual(third.recv(1), b"")

    def test_wrong_client_address(self):
        self.start(allowed="192.0.2.20")
        with self.client() as client:
            self.assertEqual(client.recv(1), b"")
        self.assertEqual(self.upstream.requests, [])

    def test_exception_and_reconnect(self):
        self.upstream.mode = "exception"
        self.start()
        self.assertEqual(self.exchange(request())[-2:], b"\x83\x02")
        self.upstream.mode = "normal"
        self.upstream.close_each = True
        self.assertEqual(self.exchange(request())[-2:], b"\xff\xff")
        time.sleep(.03)
        self.assertEqual(self.exchange(request())[-2:], b"\xff\xff")
        self.assertEqual(self.upstream.connections, 2)

    def test_no_cached_value_after_failure(self):
        self.start()
        self.assertEqual(self.exchange(request())[-2:], b"\xff\xff")
        for mode in ("wrong_tid", "truncated"):
            self.upstream.mode = mode
            self.assertEqual(self.exchange(request())[-2:], b"\x83\x0b")
        self.upstream.mode = "normal"
        self.upstream.delay = 1.3
        started = time.monotonic()
        self.assertEqual(self.exchange(request())[-2:], b"\x83\x0b")
        self.assertLess(time.monotonic()-started, 1.4)

    def test_pause_discards_inflight_reply_and_resume(self):
        self.start()
        self.upstream.delay = .2
        with self.client() as client:
            client.sendall(request())
            time.sleep(.03)
            self.process.stdin.write("p")
            self.process.stdin.flush()
            self.assertEqual(client.recv(1), b"")
        self.process.stdin.write("r")
        self.process.stdin.flush()
        time.sleep(.03)
        self.upstream.delay = 0
        self.assertEqual(self.exchange(request())[-2:], b"\xff\xff")

    def test_generation_change_discards_reply_even_after_resume(self):
        self.start()
        self.upstream.delay = .2
        with self.client() as client:
            client.sendall(request())
            time.sleep(.03)
            self.process.stdin.write("pr")
            self.process.stdin.flush()
            self.assertEqual(client.recv(1), b"")
        self.upstream.delay = 0
        with self.client(after_restart=True) as client:
            client.sendall(request())
            self.assertEqual(reply(client)[-2:], b"\xff\xff")


if __name__ == "__main__":
    unittest.main()
