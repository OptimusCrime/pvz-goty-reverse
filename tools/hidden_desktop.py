#!/usr/bin/env python3
"""Programs on a desktop of their own that is never shown (Windows): whatever window or message box they open, nobody sees it, and keyboard and mouse stay with the user."""
import ctypes, subprocess
from ctypes import wintypes
NAME, GENERIC_ALL, WAIT_TIMEOUT, WM_CLOSE = "pvz-checks", 0x10000000, 0x102, 0x10

class StartupInfo(ctypes.Structure):
    _fields_ = [("size", wintypes.DWORD), ("reserved", wintypes.LPWSTR), ("desktop", wintypes.LPWSTR), ("title", wintypes.LPWSTR), ("place", wintypes.DWORD * 7), ("flags", wintypes.DWORD),
                ("show", wintypes.WORD), ("reserved_size", wintypes.WORD), ("reserved_bytes", ctypes.c_void_p), ("handles", wintypes.HANDLE * 3)]
class ProcessInformation(ctypes.Structure):
    _fields_ = [("process", wintypes.HANDLE), ("thread", wintypes.HANDLE), ("process_id", wintypes.DWORD), ("thread_id", wintypes.DWORD)]

class Program:
    """Started when made. Ends with `end`, which stops only this one program."""
    def __init__(self, command, folder=None):
        self.kernel, self.user = ctypes.WinDLL("kernel32", use_last_error=True), ctypes.WinDLL("user32", use_last_error=True); self.user.CreateDesktopW.restype = wintypes.HANDLE
        self.desktop = self.user.CreateDesktopW(NAME, None, None, 0, GENERIC_ALL, None)  # gone with its last handle
        if not self.desktop: raise ctypes.WinError(ctypes.get_last_error())
        start = StartupInfo(size=ctypes.sizeof(StartupInfo), desktop="WinSta0\\" + NAME); self.information = ProcessInformation()
        if not self.kernel.CreateProcessW(None, ctypes.create_unicode_buffer(subprocess.list2cmdline(map(str, command))), None, None, False, 0, None, str(folder) if folder else None, ctypes.byref(start), ctypes.byref(self.information)): raise ctypes.WinError(ctypes.get_last_error())
    def wait(self, seconds):
        """The exit code; None if it still runs after so many seconds."""
        process = wintypes.HANDLE(self.information.process)
        if self.kernel.WaitForSingleObject(process, int(seconds * 1000)) == WAIT_TIMEOUT: return None
        code = wintypes.DWORD(); self.kernel.GetExitCodeProcess(process, ctypes.byref(code)); return code.value
    def windows(self):
        """Handle, title and words (of its parts) of each of its visible windows."""
        found = []; kind = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
        def text(window): room = ctypes.create_unicode_buffer(512); self.user.GetWindowTextW(wintypes.HWND(window), room, 512); return room.value
        def one(window, _):
            owner = wintypes.DWORD(); self.user.GetWindowThreadProcessId(wintypes.HWND(window), ctypes.byref(owner))
            if owner.value == self.information.process_id and self.user.IsWindowVisible(wintypes.HWND(window)):
                parts = []; self.user.EnumChildWindows(wintypes.HWND(window), kind(lambda w, _: parts.append(text(w)) or True), 0); found.append((window, text(window), " ".join(p for p in parts if p)))
            return True
        self.user.EnumDesktopWindows(wintypes.HANDLE(self.desktop), kind(one), 0); return found
    def close(self, window): self.user.PostMessageW(wintypes.HWND(window), WM_CLOSE, 0, 0)
    def end(self): self.kernel.TerminateProcess(wintypes.HANDLE(self.information.process), 1)
