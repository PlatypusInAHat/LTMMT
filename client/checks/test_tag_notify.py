"""Run after build.sh with Python 3: python client/checks/test_tag_notify.py."""
import socket
import struct
import subprocess
import tempfile
import time
import unittest
from contextlib import ExitStack
from pathlib import Path

SERVER = Path(__file__).resolve().parents[2] / "bin" / "server.exe"


class Peer:
    def __init__(self, stack, port):
        self.sock = stack.enter_context(socket.create_connection(("127.0.0.1", port), 3))
        self.stream = stack.enter_context(self.sock.makefile("rb"))

    def receive(self):
        size, = struct.unpack("!I", self.stream.read(4))
        return self.stream.read(size).decode()

    def request(self, *fields):
        data = "|".join(fields).encode()
        self.sock.sendall(struct.pack("!I", len(data)) + data)
        return self.receive()


class TagDeliveryTest(unittest.TestCase):
    def test_online_and_offline(self):
        with tempfile.TemporaryDirectory() as work, ExitStack() as stack:
            with socket.socket() as probe:
                probe.bind(("127.0.0.1", 0))
                port = probe.getsockname()[1]
            server = subprocess.Popen([SERVER, str(port)], cwd=work, stdout=subprocess.DEVNULL)
            stack.callback(server.wait, 5)
            stack.callback(server.terminate)
            for attempt in range(30):
                try:
                    alice = Peer(stack, port)
                    break
                except ConnectionRefusedError:
                    if attempt == 29 or server.poll() is not None:
                        raise
                    time.sleep(0.1)
            bob = Peer(stack, port)
            for peer, name in [(alice, "alice"), (bob, "bob")]:
                self.assertEqual(peer.request("REGISTER", name, "demo123"), "OK|registered")

            def login(peer, user):
                reply = peer.request("LOGIN", user, "demo123").split("|")
                self.assertEqual(reply[:2], ["OK", "login"])
                return reply[2]

            b = login(bob, "bob")
            self.assertEqual(bob.request("FRIEND_REQ", b, "missing"), "ERR|no_user")
            self.assertEqual(bob.request("FRIEND_REQ", b, "bob"), "ERR|self")
            self.assertEqual(bob.request("FRIEND_REQ", b, "alice"), "OK|sent")
            self.assertEqual(bob.request("FRIEND_REQ", b, "alice"), "ERR|exists")
            self.assertNotIn("missing", (Path(work) / "data/friends.txt").read_text())
            a = login(alice, "alice")
            self.assertEqual(alice.request("FRIEND_ACCEPT", a, "bob"), "OK|accepted")
            self.assertEqual(alice.request("PLACE_ADD", a, "May", "Hue", "CAFE"), "OK|place_add|1")
            self.assertEqual(alice.request("PLACE_TAG", a, "1", "bob"), "OK|tagged")
            self.assertEqual(bob.receive(), "NOTIFY|TAG|1|alice")
            self.assertEqual(bob.request("PLACE_LIST", b), "OK|list|1;alice;May;Hue;CAFE;SHARED")
            self.assertEqual(bob.request("LOGOUT"), "OK|bye")
            self.assertEqual(alice.request("PLACE_ADD", a, "Cho", "Hue", "FOOD"), "OK|place_add|2")
            self.assertEqual(alice.request("PLACE_TAG", a, "2", "bob"), "OK|tagged")
            login(bob, "bob")
            self.assertEqual(bob.receive(), "NOTIFY|TAG|2|alice")
            self.assertEqual(bob.request("LOGOUT"), "OK|bye")
            b = login(bob, "bob")
            # A replayed notification would arrive before this response.
            self.assertEqual(bob.request("TAG_LIST", b), "OK|tags|1;alice;May;Hue|2;alice;Cho;Hue")


if __name__ == "__main__":
    unittest.main()
