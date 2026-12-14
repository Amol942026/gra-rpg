"""Praca na nowych projektach. Bez odtwarzania i bez zamykania okien."""
from array import array
import hashlib
import json
import math
import os
from pathlib import Path
import shutil
import sqlite3
import struct
import time
import uuid
from contextlib import closing
from audacity_control import (BASE, AudacityError, CommandFailed, project_windows,
                              active_window, dismiss_tempo_prompt, quote, executable, EXE)

REGISTER = BASE/"audacity-managed-projects.json"


def file_sha(path):
    with open(path, "rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def decode_wav(path):
    """Cały strumień RIFF PCM16 lub float32 (również WAVE_FORMAT_EXTENSIBLE)."""
    with open(path, "rb") as f:
        magic, size, kind = struct.unpack("<4sI4s", f.read(12))
        if (magic, kind) != (b"RIFF", b"WAVE") or size+8 > os.fstat(f.fileno()).st_size:
            raise ValueError("Nieprawidłowy plik WAV.")
        fmt = None
        while f.tell()+8 <= size+8:
            tag, n = struct.unpack("<4sI", f.read(8))
            if tag == b"fmt ":
                if not 16 <= n <= 1024:
                    raise ValueError("Niepoprawna długość fmt.")
                info = f.read(n)
                fmt, ch, rate, _, align, bits = struct.unpack("<HHIIHH", info[:16])
                if fmt == 65534:
                    fmt = struct.unpack_from("<H", info, 24)[0]
            elif tag == b"data":
                if not fmt or (fmt, bits) not in ((1, 16), (3, 32)) or not ch or not rate:
                    raise ValueError("Wymagany WAV PCM16 lub float32.")
                if not n or align != ch*(bits//8) or n % align or f.tell()+n > size+8:
                    raise ValueError("Niepełne próbki.")
                samples = array("h" if fmt == 1 else "f")
                samples.fromfile(f, n//(bits//8))
                break
            else:
                f.seek(n, 1)
            f.seek(n % 2, 1)
        else:
            raise ValueError("Brak danych audio.")
    scale = 32768 if fmt == 1 else 1
    energy, peak, clipped = 0., 0, 0
    for v in samples:
        energy += v*v
        peak = max(peak, abs(v))
        clipped += (v >= scale-(fmt == 1) or v <= -scale)
    if not math.isfinite(energy):
        raise ValueError("WAV zawiera wartość nieliczbową.")
    values = array("f", (v/scale for v in samples)) if fmt == 1 else samples
    return dict(sample_rate=rate, channels=ch, bits=bits, frames=n//align, seconds=n/align/rate,
                clipped_samples=clipped, peak_dbfs=20*math.log10(peak/scale) if peak else None,
                rms=math.sqrt(energy/len(samples))/scale, sha256=file_sha(path)), values


def retained_projects():
    entries = json.loads(REGISTER.read_text("utf-8")) if REGISTER.is_file() else []
    live = {(w["pid"], w["hwnd"]): w["title"] for w in project_windows()}
    return [e for e in entries if Path(e["path"]).stem in live.get((e["pid"], e["hwnd"]), "")]


def fresh(path, suffix):
    path = Path(path).resolve()
    if path.suffix.lower() != suffix or path.exists():
        raise FileExistsError("Potrzebna nowa ścieżka "+suffix+" "+str(path))
    path.parent.mkdir(parents=True, exist_ok=True)
    return path


def verify_project(path):
    if not path.is_file():
        raise AudacityError("Nie znaleziono zapisanego AUP3.")
    with closing(sqlite3.connect(path.as_uri()+"?mode=ro", uri=True, timeout=8)) as db:
        if db.execute("PRAGMA quick_check").fetchall() != [("ok",)]:
            raise AudacityError("Niespójna baza AUP3.")
        if not db.execute("SELECT 1 FROM sampleblocks LIMIT 1").fetchone():
            raise AudacityError("AUP3 bez próbek.")


class AudacityProject:
    def __init__(self, client, row, work):
        self.client, self.row, self.work = client, row, work
        self._owned = True
        self.saved = self.exported = None

    @classmethod
    def create(cls, client, folder, name="Emberfall", project_source=None):
        if len(retained_projects()) >= 8:
            raise AudacityError("Osiem otwartych projektów. Użyj process-audio.")
        folder = Path(folder).resolve()
        folder.mkdir(parents=True, exist_ok=True)
        existing = {r["hwnd"] for r in project_windows(client.server_pid)}
        client._call("New")
        until = time.monotonic()+8
        while True:
            new = [r for r in project_windows(client.server_pid) if r["hwnd"] not in existing]
            if len(new) == 1 and active_window(new[0]):
                break
            client._tick(until, .09)
        project = cls(client, new[0], folder)
        if project.tracks():
            raise AudacityError("Nowe okno zawiera już nagrania.")
        if project_source:
            source = Path(project_source).resolve(strict=True)
            if source.suffix.lower() != ".aup3" or Path(str(source)+"-wal").exists():
                raise ValueError("Wymagany zapisany, zamknięty AUP3.")
            copy = fresh(folder/("copy-"+uuid.uuid4().hex+".aup3"), ".aup3")
            shutil.copyfile(source, copy)
            if file_sha(source) != file_sha(copy):
                raise AudacityError("Niespójna kopia projektu.")
            try:
                project.command("OpenProject2", "Filename="+quote(copy.as_posix())+" AddToHistory=0")
            except CommandFailed:
                pass  # wynik rozstrzygają tytuł kopii i GetInfo, bez ponawiania
            row = [r for r in project_windows(client.server_pid)
                   if r["hwnd"] not in existing and copy.stem in r["title"]]
            if len(row) != 1:
                raise AudacityError("Brak jednoznacznego okna prywatnej kopii.")
            project.row = row[0]
            if not project.tracks():
                raise AudacityError("Brak ścieżek w kopii.")
        project.command("SetProject", "Rate=48000")
        client._log(project=name, hwnd=project.row["hwnd"])
        return project

    def _guard(self):
        if not self._owned or executable(self.client.server_pid) != EXE:
            raise AudacityError("Projekt nie należy do tej sesji.")
        # Import2 potrafi odpowiedzieć przed zamknięciem okna postępu.
        # Poczekaj na własne aktywne okno, nie powtarzając importu ani efektu.
        until = time.monotonic()+3
        dismissed = False
        while True:
            windows = project_windows(self.client.server_pid)
            if not any(r["hwnd"] == self.row["hwnd"] for r in windows):
                raise AudacityError("Brak okna własnego projektu.")
            if active_window(self.row):
                return
            if any(r["hwnd"] != self.row["hwnd"] and active_window(r) for r in windows):
                raise AudacityError("Zmieniono aktywny projekt. Przerwano bez przełączania okien.")
            if not dismissed:
                dismissed = dismiss_tempo_prompt(self.row)
            self.client._tick(until, .045)

    def command(self, name, params=""):
        self._guard()
        return self.client._call(name, params, timeout=95)

    def tracks(self):
        self._guard()
        return self.client.info("Tracks")

    def import_audio(self, source):
        path = Path(source).resolve(strict=True)
        before = len(self.tracks())
        self.command("Import2", "Filename="+quote(path.as_posix()))
        if len(self.tracks()) != before+1:
            raise AudacityError("Import nie zwrócił jednej ścieżki.")
        self.command("SetProject", "Rate=48000")

    def select_all(self):
        self.command("SelectAll")

    def select_time(self, start, end):
        if not 0 <= start < end or not math.isfinite(end):
            raise ValueError("Nieprawidłowy przedział.")
        self.command("SelectTime", f"Start={start:.9f} End={end:.9f} RelativeTo=ProjectStart")

    def trim(self, start, end):
        self.select_all()
        self.select_time(start, end)
        self.command("Trim")
        self.select_all()

    def normalize(self, db):
        if not -60 <= db <= -1:
            raise ValueError("Niewłaściwy poziom szczytowy.")
        schema = self.client.help("Normalize")
        params = dict(PeakLevel=db, ApplyVolume=1, RemoveDcOffset=1, StereoIndependent=0)
        if not set(params) <= {p["key"] for p in schema["params"]}:
            raise AudacityError("Niezgodny schemat Normalize.")
        self.command("Normalize", " ".join(f"{k}={v}" for k, v in params.items()))

    def export_wav(self, path):
        target = fresh(path, ".wav")
        self.select_all()
        self.command("Export2", "Filename="+quote(target.as_posix())+" NumChannels=2")
        stats, _ = decode_wav(target)
        if (stats["channels"], stats["sample_rate"], stats["bits"]) != (2, 48000, 16):
            raise AudacityError("Nieprawidłowy format eksportu.")
        if stats["clipped_samples"] or stats["rms"] <= 0:
            raise AudacityError("Przesterowanie lub cisza w eksporcie.")
        self.exported = target
        return stats

    def save_project(self, path):
        target = fresh(path, ".aup3")
        self.command("SaveProject2", "Filename="+quote(target.as_posix())+" AddToHistory=0")
        verify_project(target)
        self.saved = target

    def release_saved_project(self):
        if not self._owned or not self.saved or not self.exported:
            raise AudacityError("Najpierw zapisz projekt i sprawdź WAV.")
        if not any(r["hwnd"] == self.row["hwnd"] and self.saved.stem in r["title"]
                   for r in project_windows(self.client.server_pid)):
            raise AudacityError("Brak okna zapisanego projektu.")
        item = dict(status="saved_project_retained", pid=self.client.server_pid,
                    hwnd=self.row["hwnd"], path=str(self.saved))
        tmp = REGISTER.with_suffix("."+uuid.uuid4().hex+".tmp")
        tmp.write_text(json.dumps([*retained_projects(), item], indent=2), encoding="utf-8")
        os.replace(tmp, REGISTER)
        self._owned = False
        return item

    def close_project(self):
        raise AudacityError("Zamykanie projektu jest wyłączone. Użyj release_saved_project().")
