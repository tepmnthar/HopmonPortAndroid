"""Smoke-test the actual Windows setup dialog in an isolated install."""
import ctypes as c
from ctypes import wintypes as w
from pathlib import Path
from tempfile import TemporaryDirectory
from time import monotonic, sleep
import subprocess, sys, zipfile, shutil

base = Path(__file__).resolve().parents[1]
user = c.WinDLL('user32', use_last_error=True)
# Match SDL's client pixel coordinates on scaled desktops.
if hasattr(user, 'SetThreadDpiAwarenessContext'):
    user.SetThreadDpiAwarenessContext(c.c_void_p(-4))
else:
    user.SetProcessDPIAware()
callback = c.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM)


def win(name, result, *args):
    fn = getattr(user, name)
    fn.restype, fn.argtypes = result, args
    return fn


enum_windows = win('EnumWindows', w.BOOL, callback, w.LPARAM)
owner = win('GetWindowThreadProcessId', w.DWORD, w.HWND, c.POINTER(w.DWORD))
control = win('GetDlgItem', w.HWND, w.HWND, c.c_int)
enabled = win('IsWindowEnabled', w.BOOL, w.HWND)
title = win('GetWindowTextW', c.c_int, w.HWND, w.LPWSTR, c.c_int)
send = win('SendMessageW', w.LPARAM, w.HWND, w.UINT, w.WPARAM, w.LPARAM)
post = win('PostMessageW', w.BOOL, w.HWND, w.UINT, w.WPARAM, w.LPARAM)
client = win('GetClientRect', w.BOOL, w.HWND, c.POINTER(w.RECT))


def wait_for(proc, caption):
    handles = []
    @callback
    def inspect(hwnd, _):
        pid = w.DWORD()
        owner(hwnd, c.byref(pid))
        if pid.value == proc.pid:
            text = c.create_unicode_buffer(128)
            title(hwnd, text, len(text))
            if text.value == caption and (caption != 'Hopmon' or (control(hwnd, 1005) and read(control(hwnd, 1005)))):
                handles.append(hwnd)
        return True
    end = monotonic() + 15
    while monotonic() < end and proc.poll() is None:
        enum_windows(inspect, 0)
        if handles:
            return handles[0]
        sleep(.05)
    raise RuntimeError((caption, proc.poll()))


def read(hwnd):
    text = c.create_unicode_buffer(512)
    send(hwnd, 0x000D, len(text), c.addressof(text))
    return text.value


def click(dlg, button):
    assert post(control(dlg, button), 0x00F5, 0, 0)


with TemporaryDirectory(dir=base/'build', prefix='setup-') as tmp:
    folder = Path(tmp)
    with zipfile.ZipFile(base/'Hopmon-SDL3-Windows-x64-engine-only.zip') as package:
        package.extractall(folder)
    archive = folder/'Hopmon_v2.0_Win_Preinstalled_EN.zip'
    config = folder/'HopmonDisplay.cfg'
    for phase in ('empty', 'import', 'offline'):
        if phase == 'import':
            shutil.copyfile(sys.argv[1], archive)
        if phase == 'offline':
            archive.unlink()
        info = subprocess.STARTUPINFO()
        info.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        info.wShowWindow = subprocess.SW_HIDE
        proc = subprocess.Popen([folder/'Hopmon-SDL3.exe'], cwd=folder, startupinfo=info)
        try:
            dlg = wait_for(proc, 'Hopmon')
            path, browse, size, mode = (control(dlg, i) for i in range(1001, 1005))
            assert all((path, browse, size, mode))
            assert send(mode, 0x0146, 0, 0) == 5
            assert enabled(browse)
            assert bool(enabled(control(dlg, 1))) == (phase != 'empty')
            if phase == 'empty':
                assert read(size) == '960x720'
                click(dlg, 2)
            elif phase == 'import':
                assert archive.name in read(path), read(path)
                custom = c.create_unicode_buffer('888x555')
                assert send(size, 0x000C, 0, c.addressof(custom))
                assert send(mode, 0x014E, 4, 0) == 4
                click(dlg, 1)
                game = wait_for(proc, 'Hopmon 2.0')
                sleep(.5)
                rect = w.RECT()
                assert client(game, c.byref(rect))
                assert (rect.right, rect.bottom) == (888, 555), (rect.right, rect.bottom)
                assert post(game, 0x0010, 0, 0)
            else:
                assert 'Verified' in read(path), read(path)
                assert read(size) == '888x555'
                assert send(mode, 0x0147, 0, 0) == 4
                send(mode, 0x014E, 0, 0)
                click(dlg, 2)
            assert proc.wait(timeout=10) == 0
            if phase == 'empty':
                assert not config.exists()
            else:
                assert config.read_text().split() == ['888x555', '16:9']
                assert len(list((folder/'HopmonData').iterdir())) == 136
            print('Setup dialog:',phase,'OK',flush=True)
        finally:
            if proc.poll() is None:
                proc.terminate()
                proc.wait(timeout=10)
