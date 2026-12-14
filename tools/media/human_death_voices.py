"""Cichy montaż okrzyków. Używa wyłącznie lokalnych plików, bez podmiany plików gry."""
import argparse
from array import array
import hashlib
import json
import math
from pathlib import Path
import re
import subprocess
import time
import wave

from media_pipeline import process_audio

RATE = 48000
# Nazwa ujęcia HaelDB, początek bez rozbiegu, tempo odtwarzania.
ENDS = {"yell1": 2.71, "yell2": 1.71, "2yell11": 1.24, "2yell5": 1.60, "2yell8": 1.30}
TAKES = {
    "forest-bandit": [("3yell10", .205, 1.), ("3yell15", .075, .98), ("3yell11", .475, 1.)],
    "glass-reaper": [("2yell5", .315, .966), ("2yell8", .155, .95), ("2yell11", .325, .968)],
    "obsidian-sentinel": [("yell2", .345, .895), ("yell4", .475, .908), ("yell1", 1.485, .91)],
}
# Filtr głosu, odbicia w ms i ich amplitudy, wejście i poziom efektu względem szczytu głosu.
ROOMS = {
    "forest-bandit": ("equalizer=f=1900:t=q:w=1:g=1", [(31, .035), (46, .018)], .76, -24),
    "glass-reaper": ("equalizer=f=3100:t=q:w=1:g=-1.6",
                     [(33, .09), (51, .067), (83, .052), (115, .034), (169, .018)], .54, -24),
    "obsidian-sentinel": ("equalizer=f=330:t=q:w=1:g=1.5,lowpass=f=9100",
                          [(18, .066), (29, .048), (56, .035), (83, .018)], .28, -25),
}


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def write_json(path, obj):
    path.write_text(json.dumps(obj, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def ffmpeg(*args):
    return subprocess.run(["ffmpeg", "-nostdin", "-hide_banner", "-nostats", *args],
                          capture_output=True, check=True, creationflags=subprocess.CREATE_NO_WINDOW)


def measure(path):
    log = ffmpeg("-i", path, "-af", "loudnorm=I=-16:TP=-2:LRA=11:print_format=json",
                 "-f", "null", "-").stderr.decode("utf-8", "replace")
    stats = json.loads(re.findall(r'\{\s*"input_i".*?\}', log, re.S)[-1])
    return {"LUFS": float(stats["input_i"]), "dBTP": float(stats["input_tp"])}


def mono(source, chain):
    raw = ffmpeg("-v", "error", "-i", source, "-af", chain, "-ac", "1",
                 "-ar", str(RATE), "-f", "f32le", "pipe:1").stdout
    data = array("f", raw)
    peak = max(map(abs, data))
    if not .0001 < peak < 4:
        raise ValueError(f"Nieprawidłowe wejście {source}")
    return array("f", (a / peak for a in data))


def mix(voice, room, foley):
    """Głos pośrodku, tylko odbicia lekko rozsunięte w panoramie."""
    _, taps, onset, db = room
    start = int(onset * len(voice))
    size = max(len(voice) + int(RATE * .22), start + len(foley))
    samples = array("d", [0.]) * (2 * size)
    for i, x in enumerate(voice):
        y = x * min(1., i / 120, (len(voice) - 1 - i) / 2880)
        samples[2*i] = samples[2*i+1] = y
    for side in range(2):
        for j, (ms, gain) in enumerate(taps):
            delay = round((ms + (3 if (side + j) % 2 else 0)) * RATE / 1000)
            # Odbicia tracą górę pasma, a oryginalny głos zostaje wyraźny.
            low = 0.
            for i, x in enumerate(voice):
                low += .32 * (x * min(1., i / 120, (len(voice) - 1 - i) / 2880) - low)
                samples[2*(i+delay)+side] += low * gain
    for i, x in enumerate(foley):
        y = x * min(1., i / 480, (len(foley) - 1 - i) / 2200) * 10**(db/20)
        samples[2*(start+i)] += y
        samples[2*(start+i)+1] += y
    last = next(i for i in range(size-1, 0, -1) if abs(samples[2*i])+abs(samples[2*i+1]) > .006)
    samples = samples[:2*(last+1440)]
    for i in range(1440):
        samples[-2*i-1] *= i/1440
        samples[-2*i-2] *= i/1440
    return samples


def write_wav(path, data):
    with path.open("xb") as stream, wave.open(stream, "wb") as file:
        file.setparams((2, 2, RATE, 0, "NONE", "not compressed"))
        file.writeframes(data)


def produce(source, dest, log):
    started = time.monotonic()
    dest.mkdir(parents=True, exist_ok=False)
    log.mkdir(parents=True, exist_ok=True)
    offsets = {}
    reel = bytearray()
    for species, takes in TAKES.items():
        room = ROOMS[species]
        stem = source/"stems"/(species+".flac")
        foley = mono(stem, "highpass=f=135,lowpass=f=7600,atrim=duration=0.81")
        for j, (take, start, speed) in enumerate(takes, 1):
            name = species + "-dying" + ("" if j == 1 else f"-v{j}")
            original = source/"raw"/(take+".wav")
            filters = (f"atrim=start={start}:end={ENDS.get(take, 5)},asetpts=PTS-STARTPTS,asetrate={round(44100*speed)},"
                       f"aresample={RATE},highpass=f=83,lowpass=f=14400,{room[0]},"
                       "acompressor=threshold=0.075:ratio=2.2:attack=4:release=85:knee=3")
            voice = mono(original, filters)
            samples = mix(voice, room, foley)
            pre = log/(name+"-pre.wav")
            peak = max(map(abs, samples))
            write_wav(pre, array("h", (round(x*24000/peak) for x in samples)).tobytes())
            stats = measure(pre)
            gain = min(-15.8 - stats["LUFS"], -2.95 - stats["dBTP"])
            scale = 24000/peak * 10**(gain/20)
            data = array("h", (round(x*scale) for x in samples)).tobytes()
            offsets[name] = dict(take=original.name, source_sha256=digest(original), start=start,
                                 speed=speed, effect=stem.name, effect_sha256=digest(stem),
                                 offset=len(reel)//4, frames=len(data)//4, gain_db=round(gain, 3))
            reel.extend(data)
            reel.extend(bytes(4*4800))
    write_wav(dest/"reel.wav", reel)
    write_json(log/"cuts.json", offsets)
    edit = process_audio({"inputs": [str(dest/"reel.wav")], "normalize_db": -5.3,
                          "project": str(dest/"Krzyki.aup3"), "output": str(dest/"master.wav")},
                         log, "voices")
    write_json(log/"edit.json", edit)
    with wave.open(str(dest/"master.wav")) as master:
        if master.getparams()[:4] != (2, 2, RATE, len(reel)//4):
            raise ValueError("Format lub długość mastera uległy zmianie.")
        for name, cue in offsets.items():
            master.setpos(cue["offset"])
            data = master.readframes(cue["frames"])
            path = dest/(name+".wav")
            write_wav(path, data)
            pcm = array("h", data)
            cue.update(measure(path), sha256=digest(path), peak=max(map(abs, pcm)),
                       onset_ms=round(next(i for i, x in enumerate(pcm) if abs(x)>580)/96, 2))
            if (not -17.5 <= cue["LUFS"] <= -14.5 or cue["dBTP"] > -1.6 or
                    cue["peak"] >= 32767 or cue["onset_ms"] > 40 or
                    max(map(abs, pcm[:2]+pcm[-2:])) > 2):
                raise ValueError(f"Błąd kontroli {name}: {cue}")
    if len({c["sha256"] for c in offsets.values()}) != len(offsets):
        raise ValueError("Identyczne warianty")
    write_json(dest/"voices.json", offsets)
    print(edit.get("engine", "Audacity"), len(offsets), round(time.monotonic()-started, 3))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--no-audio", required=True, action="store_true")
    parser.add_argument("source", type=Path, help="Katalog z raw/*.wav i stems/*.flac")
    parser.add_argument("delivery", type=Path, help="Nowy katalog wynikowy")
    parser.add_argument("log", type=Path, help="Katalog kontroli i receptury")
    args = parser.parse_args()
    produce(args.source.resolve(), args.delivery.resolve(), args.log.resolve())
