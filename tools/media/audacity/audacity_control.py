"""Cichy klient mod-script-pipe dla Audacity 3.7.9 (Windows, bez zależności)."""
import argparse
import ctypes as C
from ctypes import wintypes as W
import json
import os
from pathlib import Path
import re
import subprocess
import threading
import time
import uuid

K = C.WinDLL("kernel32", use_last_error=True)
U = C.WinDLL("user32", use_last_error=True)
P = C.POINTER(W.DWORD)
CALLBACK = C.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
BASE = Path(r"C:\AI2D\audio\scripts")
PORTABLE = Path(os.environ["LOCALAPPDATA"])/"Programs/CodexAudio/audacity-win-3.7.9-64bit/Audacity.exe"
EXE = PORTABLE if PORTABLE.is_file() else Path(r"C:\Program Files\Audacity\Audacity.exe")


def bind(lib, name, result, *args):
    fn = getattr(lib, name)
    fn.restype, fn.argtypes = result, args
    return fn


handle, num, ptr, flag = W.HANDLE, W.DWORD, C.c_void_p, W.BOOL
open_pipe = bind(K, "CreateFileW", handle, W.LPCWSTR, num, num, ptr, num, num, handle)
owner = bind(K, "GetNamedPipeServerProcessId", flag, handle, P)
peek = bind(K, "PeekNamedPipe", flag, handle, ptr, num, P, P, P)
read = bind(K, "ReadFile", flag, handle, ptr, num, P, ptr)
write = bind(K, "WriteFile", flag, handle, ptr, num, P, ptr)
close = bind(K, "CloseHandle", flag, handle)
open_process = bind(K, "OpenProcess", handle, num, flag, num)
process_name = bind(K, "QueryFullProcessImageNameW", flag, handle, num, W.LPWSTR, P)
wait = bind(K, "WaitForSingleObject", num, handle, num)
make_mutex = bind(K, "CreateMutexW", handle, ptr, flag, W.LPCWSTR)
release = bind(K, "ReleaseMutex", flag, handle)
enum = bind(U, "EnumWindows", flag, CALLBACK, W.LPARAM)
window_pid = bind(U, "GetWindowThreadProcessId", num, W.HWND, P)
title = bind(U, "GetWindowTextW", C.c_int, W.HWND, W.LPWSTR, C.c_int)
window_class = bind(U, "GetClassNameW", C.c_int, W.HWND, W.LPWSTR, C.c_int)
parent = bind(U, "GetWindow", W.HWND, W.HWND, W.UINT)
running_client = threading.Lock()


class AudacityError(RuntimeError):
    pass


class CommandFailed(AudacityError):
    pass


def executable(pid):
    process = open_process(0x101000, False, pid)  # SYNCHRONIZE | QUERY_LIMITED_INFORMATION
    if not process:
        return None
    try:
        path, n = C.create_unicode_buffer(4096), num(4096)
        if wait(process, 0) == 258 and process_name(process, 0, path, C.byref(n)):
            return Path(path.value)
    finally:
        close(process)


def project_windows(pid=None):
    rows = []

    @CALLBACK
    def visit(hwnd, _):
        proc, name, kind = num(), C.create_unicode_buffer(1024), C.create_unicode_buffer(128)
        tid = window_pid(hwnd, C.byref(proc))
        if (pid is None or proc.value == pid) and not parent(hwnd, 4):
            window_class(hwnd, kind, len(kind))
            if kind.value.startswith("wxWindow") and title(hwnd, name, len(name)):
                if executable(proc.value) == EXE:
                    rows.append(dict(hwnd=hwnd, pid=proc.value, thread=tid, title=name.value))
        return True

    if not enum(visit, 0):
        raise C.WinError(C.get_last_error())
    return rows


class GuiInfo(C.Structure):
    _fields_ = [("cbSize", num), ("flags", num), ("active", handle),
                ("rest", handle*5), ("rcCaret", W.RECT)]


gui_info = bind(U, "GetGUIThreadInfo", flag, num, C.POINTER(GuiInfo))


def active_window(row):
    info = GuiInfo()
    info.cbSize = C.sizeof(info)
    return bool(gui_info(row["thread"], C.byref(info)) and info.active == row["hwnd"])


def skip_hidden_recovery(row, dialog):
    """Tylko Pomiń w ukrytej sesji CodexAudio. Nie otwieraj i nie odrzucaj projektów."""
    visible = bind(U, "IsWindowVisible", flag, handle)
    # wxWidgets może pokazać sam dialog, choć okno główne uruchomiono z SW_HIDE.
    # Nie obsługuj w ten sposób sesji z widocznym oknem projektu.
    if EXE != PORTABLE or any(visible(w["hwnd"]) for w in project_windows(row["pid"])):
        return False
    pid, label = num(), C.create_unicode_buffer(128)
    if (window_pid(dialog, C.byref(pid)) != row["thread"] or pid.value != row["pid"]
            or not title(dialog, label, len(label)) or label.value != "Automatic Crash Recovery"):
        return False
    matches = []

    @CALLBACK
    def button(hwnd, _):
        kind = C.create_unicode_buffer(48)
        if (window_class(hwnd, kind, len(kind)) and kind.value.lower() == "button"
                and title(hwnd, label, len(label)) and label.value.replace("&", "") in {"Skip", "Pomiń"}
                and window_pid(hwnd, C.byref(pid)) == row["thread"] and pid.value == row["pid"]):
            matches.append(hwnd)
        return True

    children = bind(U, "EnumChildWindows", flag, handle, CALLBACK, W.LPARAM)
    children(dialog, button, 0)
    if len(matches) != 1 or visible(row["hwnd"]):
        return False
    post = bind(U, "PostMessageW", flag, handle, W.UINT, W.WPARAM, W.LPARAM)
    return bool(post(matches[0], 0xF5, 0, 0))  # BM_CLICK


def dismiss_tempo_prompt(row):
    """Odrzuć propozycję zmiany tempa tylko w oknie własnego importu."""
    info = GuiInfo()
    info.cbSize = C.sizeof(info)
    if not gui_info(row["thread"], C.byref(info)) or not info.active or parent(info.active, 4) != row["hwnd"]:
        return False
    label = C.create_unicode_buffer(128)
    title(info.active, label, len(label))
    if label.value not in {"Music Import", "Import muzyki"}:
        return False
    no = bind(U, "GetDlgItem", handle, handle, C.c_int)(info.active, 5104)
    if not no or not title(no, label, len(label)) or label.value.replace("&", "") not in {"No", "Nie"}:
        return False
    return bool(bind(U, "PostMessageW", flag, handle, W.UINT, W.WPARAM, W.LPARAM)(no, 0xF5, 0, 0))


def quote(value):
    text = str(value)
    if any(c in text for c in '"\0\r\n'):
        raise ValueError("Niedozwolony znak w parametrze.")
    return '"' + text + '"'


def parse_json(raw):
    # Audacity 3.7.9 podaje domyślną ścieżkę Export2 z pojedynczymi ukośnikami.
    try:
        return json.loads(raw)
    except json.JSONDecodeError:
        clean = re.sub(r'"[a-zA-Z]:\\[^"]*"', lambda m: m[0].replace("\\", "\\\\"), raw)
        return json.loads(clean)


class AudacityClient:
    # Polecenia edycji pozostają prywatne dla AudacityProject.
    _allowed = frozenset("Help GetInfo Message New OpenProject2 SaveProject2 Export2 Import2 "
                         "SelectAll SelectTime SelectTracks SetTrackAudio SetProject Trim "
                         "Align_StartToZero Normalize FadeIn FadeOut Echo MixAndRender".split())

    def __init__(self, *, auto_start=False, log_path=None, timeout=35, cancel=None):
        self.auto_start, self.timeout = auto_start, timeout
        self.log_path = Path(log_path) if log_path else BASE/("connection-"+uuid.uuid4().hex+".jsonl")
        self.cancel = cancel or threading.Event()
        self.pipes, self.mutex, self.server_pid = [], None, None
        self._held = False
        self._buffer = b""
        self.started_pid = None
        self._recovery_pending = False
        self._local = False

    def _log(self, **data):
        self.log_path.parent.mkdir(exist_ok=True, parents=True)
        with self.log_path.open("a", encoding="utf-8") as f:
            f.write(json.dumps(dict(time=time.time(), pid=self.server_pid, **data), ensure_ascii=False)+"\n")

    def __enter__(self):
        if not running_client.acquire(False):
            raise AudacityError("Inna sesja steruje programem.")
        self._local = True
        try:
            self.mutex = make_mutex(None, False, r"Local\EmberfallAudacityScriptPipe")
            if not self.mutex or wait(self.mutex, 1000) not in (0, 128):
                raise AudacityError("Potoki są używane przez inny proces.")
            self._held = True
            return self.connect()
        except BaseException:
            self.__exit__(None, None, None)
            raise

    def _disconnect(self):
        for pipe in self.pipes:
            close(pipe)
        self.pipes.clear()
        self._buffer = b""

    def __exit__(self, *_):
        self._disconnect()
        if self.mutex:
            if self._held:
                release(self.mutex)
            close(self.mutex)
        if self._local:
            running_client.release()
        self.mutex = None
        self._held = self._local = False

    def _tick(self, until, delay=.015):
        if self.cancel.wait(delay):
            raise AudacityError("Anulowano. Sprawdź stan projektu.")
        if time.monotonic() >= until:
            raise TimeoutError("Brak odpowiedzi Audacity. Sprawdź stan projektu przed dalszą pracą.")

    def _start(self):
        si = subprocess.STARTUPINFO()
        si.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        si.wShowWindow = subprocess.SW_HIDE
        proc = subprocess.Popen([str(EXE)], cwd=EXE.parent, stdin=subprocess.DEVNULL,
                                stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                                startupinfo=si, creationflags=subprocess.DETACHED_PROCESS)
        self.started_pid = proc.pid
        self._log(started=proc.pid)

    def connect(self):
        if not self._held:
            raise AudacityError("Połączenie wymaga blokady.")
        self._disconnect()
        until = time.monotonic()+self.timeout
        if not project_windows() and self.auto_start and not self.started_pid and not self.server_pid:
            self._start()
        while True:
            try:
                for pipe, mode in (("ToSrvPipe", 0x40000000), ("FromSrvPipe", 0x80000000)):
                    h = open_pipe("\\\\.\\pipe\\"+pipe, mode, 0, None, 3, 0, None)
                    if h == handle(-1).value:
                        raise C.WinError(C.get_last_error())
                    self.pipes.append(h)
                    pid = num()
                    if not owner(h, C.byref(pid)):
                        raise C.WinError(C.get_last_error())
                    if executable(pid.value) != EXE or self.server_pid not in (None, pid.value):
                        raise AudacityError("Niewłaściwy właściciel potoku "+pipe)
                    self.server_pid = pid.value
                while not project_windows(self.server_pid):
                    self._tick(until, .09)
                for row in project_windows(self.server_pid):
                    info = GuiInfo()
                    info.cbSize = C.sizeof(info)
                    if gui_info(row["thread"], C.byref(info)) and info.active:
                        label = C.create_unicode_buffer(128)
                        title(info.active, label, len(label))
                        if label.value == "Automatic Crash Recovery":
                            if (not self.auto_start or self._recovery_pending
                                    or not skip_hidden_recovery(row, info.active)):
                                raise AudacityError("Audacity czeka na decyzję o odzyskiwaniu projektów. "
                                                    "Opcja Pomiń pozostawia je do późniejszego odzyskania.")
                            self._recovery_pending = True
                            self._log(recovery="skip_requested", projects_preserved=True)
                            dialog = info.active
                            while gui_info(row["thread"], C.byref(info)) and info.active == dialog:
                                self._tick(until, .09)
                            self._log(recovery="dialog_dismissed")
                # Odrzuć spóźnione odpowiedzi z poprzedniej sesji.
                marker = "emberfall_"+uuid.uuid4().hex
                self._send("Message: Text="+quote(marker))
                while True:
                    reply = self._receive(until, handshake=True)
                    if marker in reply:
                        break
                    if not reply:
                        self._tick(until, .1)
                        marker = "emberfall_"+uuid.uuid4().hex
                        self._send("Message: Text="+quote(marker))
                self.help("Help")
                self.info("Tracks")
                self._log(ready=True)
                return self
            except OSError as exc:
                self._disconnect()
                if isinstance(exc, TimeoutError) or getattr(exc, "winerror", 0) not in (2, 109, 231, 232, 233):
                    raise
                self._tick(until, .12)

    def _send(self, text):
        if self.cancel.is_set() or len(self.pipes) != 2:
            raise AudacityError("Brak aktywnej sesji.")
        frame = (text+"\r\n\0").encode("utf-8")
        if len(frame)>1000 or any(c in text for c in "\r\n\0"):
            raise ValueError("Nieprawidłowa długość lub składnia polecenia.")
        n = num()
        if not write(self.pipes[0], frame, len(frame), C.byref(n), None) or n.value != len(frame):
            raise C.WinError(C.get_last_error())

    def _receive(self, until, *, handshake=False):
        started = time.monotonic()
        while True:
            # Na starcie mod-script-pipe może zwrócić sam pusty wiersz.
            if handshake and self._buffer and not self._buffer.strip() and time.monotonic()-started>.65:
                self._buffer = b""
                return ""
            match = re.search(rb"BatchCommand finished:\s*(OK|Failed!?)", self._buffer)
            if match:
                reply = self._buffer[:match.end()].decode("utf-8", "replace").strip()
                self._buffer = self._buffer[match.end():]
                return reply
            self._tick(until)
            n = num()
            if not peek(self.pipes[1], None, 0, None, C.byref(n), None):
                raise C.WinError(C.get_last_error())
            if n.value:
                data = C.create_string_buffer(min(n.value, 65536))
                ok = read(self.pipes[1], data, len(data), C.byref(n), None)
                if not ok and C.get_last_error() != 234:
                    raise C.WinError(C.get_last_error())
                self._buffer += data.raw[:n.value].replace(b"\0", b"")

    def _call(self, name, params="", *, timeout=None):
        if name not in self._allowed:
            raise AudacityError("Niedozwolone polecenie.")
        started = time.monotonic()
        text = name+": "+params
        try:
            self._send(text)
            raw = self._receive(started+(timeout or self.timeout))
        except (AudacityError, OSError) as exc:
            self._log(command=text, error=str(exc), pending=True)
            self._disconnect()
            raise
        ok = raw.endswith("finished: OK")
        self._log(command=text, ok=ok, elapsed=round(time.monotonic()-started, 4))
        if not ok:
            raise CommandFailed(raw[:512])
        return raw.rsplit("BatchCommand finished:", 1)[0].strip()

    def help(self, name):
        if not re.fullmatch(r"[a-zA-Z0-9_]+", name):
            raise ValueError(name)
        return parse_json(self._call("Help", "Command="+name))

    def info(self, kind):
        if kind not in {"Tracks", "Clips", "Selection", "Project", "Boxes"}:
            raise ValueError(kind)
        return parse_json(self._call("GetInfo", "Type="+kind))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--no-audio", action="store_true", required=True)
    parser.parse_args()
    with AudacityClient(auto_start=True) as client:
        print(json.dumps(dict(status="PASS", pid=client.server_pid, projects=len(project_windows(client.server_pid)),
                              audio_played=False, log=str(client.log_path))))
