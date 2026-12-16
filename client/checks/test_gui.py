"""Windows desktop acceptance test. Run after build.sh: python client/checks/test_gui.py."""
import ctypes as ct
import socket
import subprocess
import tempfile
import time
import unittest
from pathlib import Path

BIN = Path(__file__).resolve().parents[2] / 'bin'
ui = ct.windll.user32
LOGIN, REGISTER, PLACES, FRIENDS, TAGS, LOGOUT, REFRESH, ADD = range(101, 109)
INVITE, ACCEPT, TAG = 111, 112, 115
WM_SETTEXT, WM_GETTEXT, BM_CLICK = 12, 13, 245
LB_SETCURSEL, LB_SETSEL, LB_FINDSTRINGEXACT = 0x186, 0x185, 0x1a2


def wait_for(check):
    deadline = time.monotonic() + 5
    while time.monotonic() < deadline:
        result = check()
        if result:
            return result
        time.sleep(.05)
    raise AssertionError(f'Timed out waiting for {check}')


class Window:
    def __init__(self, process):
        def find():
            hwnd = 0
            while True:
                hwnd = ui.FindWindowExW(0, hwnd, 'LocationApp', None)
                if not hwnd:
                    return 0
                pid = ct.c_ulong()
                ui.GetWindowThreadProcessId(hwnd, ct.byref(pid))
                if pid.value == process.pid:
                    return hwnd
        self.hwnd = wait_for(find)

    def control(self, kind, index=0):
        hwnd = 0
        for _ in range(index + 1):
            hwnd = ui.FindWindowExW(self.hwnd, hwnd, kind, None)
            if not hwnd:
                raise AssertionError(f'Missing {kind} control {index}')
        return hwnd

    def click(self, button):
        hwnd = ui.GetDlgItem(self.hwnd, button)
        if not hwnd:
            raise AssertionError(f'Missing button {button}')
        ui.SendMessageW(hwnd, BM_CLICK, 0, 0)

    def enter(self, text, index=0):
        ui.SendMessageW(self.control('Edit', index), WM_SETTEXT, 0, text)

    def contains(self, row):
        return ui.SendMessageW(self.control('ListBox'), LB_FINDSTRINGEXACT, -1, row) >= 0

    def notice(self):
        text = ct.create_unicode_buffer(512)
        ui.SendMessageW(self.control('Static'), WM_GETTEXT, len(text), text)
        return text.value


class GuiTest(unittest.TestCase):
    def launch(self, *args, cwd):
        startup = subprocess.STARTUPINFO()
        startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        process = subprocess.Popen(args, cwd=cwd, startupinfo=startup)
        self.addCleanup(process.wait, 5)
        self.addCleanup(process.terminate)
        return process

    def test_share_place(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        with socket.socket() as reservation:
            reservation.bind(('127.0.0.1', 0))
            port = str(reservation.getsockname()[1])
        self.launch(BIN / 'server.exe', port, cwd=directory.name)
        def ready():
            try:
                with socket.create_connection(('127.0.0.1', int(port)), .2):
                    return True
            except OSError:
                return False
        wait_for(ready)
        users = []
        for username in ('alice', 'bob'):
            window = Window(self.launch(BIN / 'client-gui.exe', '127.0.0.1', port, cwd=directory.name))
            window.enter(username)
            window.enter('demo123', 1)
            window.click(REGISTER)
            window.click(LOGIN)
            window.click(FRIENDS)
            users.append(window)
        alice, bob = users
        alice.enter('bob')
        alice.click(INVITE)
        bob.click(REFRESH)
        self.assertTrue(bob.contains('alice;PENDING;IN'))
        bob.enter('alice')
        bob.click(ACCEPT)
        alice.click(PLACES)
        alice.enter('Quán Mây')
        alice.enter('Huế', 1)
        ui.SendMessageW(alice.control('ComboBox'), 0x14e, 1, 0)  # CB_SETCURSEL, CAFE
        alice.click(ADD)
        self.assertTrue(alice.contains('1;alice;Quán Mây;Huế;CAFE;OWN'))
        ui.SendMessageW(alice.control('ListBox'), LB_SETCURSEL, 0, 0)
        ui.SendMessageW(alice.control('ListBox', 1), LB_SETSEL, 1, 0)
        alice.click(TAG)
        wait_for(lambda: bob.notice() == 'NOTIFY|TAG|1|alice')
        bob.click(PLACES)
        self.assertTrue(bob.contains('1;alice;Quán Mây;Huế;CAFE;SHARED'))
        bob.click(TAGS)
        self.assertTrue(bob.contains('1;alice;Quán Mây;Huế'))
        bob.click(LOGOUT)
        alice.click(LOGOUT)


if __name__ == '__main__':
    unittest.main()
