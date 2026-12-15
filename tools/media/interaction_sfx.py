"""Montaż efektów interakcji. Wszystkie czasy warstw są podane w milisekundach."""
import argparse
from array import array
from functools import lru_cache
import hashlib
import json
import math
from pathlib import Path
import re
import subprocess
import time
import wave

from asset_tools import sha, write_json
from game_import import validate_audio
from media_pipeline import process_audio

RATE = 48000
# Długość, poziom w LUFS i siła wczesnych odbić. Zamek i monety wymagają
# więcej zapasu w szczytach niż ciągły dźwięk wody.
MIX = {
    "chest-open": (1010, -18.5, .08),
    "fountain-health": (1280, -18, .10),
    "fountain-mana": (1280, -18, .10),
    "tower-renewal": (1530, -18, .14),
    "stairs-up": (890, -19.5, .18),
    "stairs-down": (870, -19.5, .18),
    "merchant-buy": (630, -20, .06),
    "merchant-sell": (720, -20, .06),
    "teleport-cast": (980, -18.5, .14),
    "pause-hover": (125, -28, .04),
}


def ffmpeg(*args):
    return subprocess.run(["ffmpeg", "-nostdin", "-hide_banner", "-nostats", *args],
                          capture_output=True, check=True, creationflags=subprocess.CREATE_NO_WINDOW)


def measure(path):
    # Krótszy sygnał dopełniamy do jednego bloku EBU tylko na czas pomiaru.
    log = ffmpeg("-i", path, "-af", "apad=whole_len=19200,loudnorm=I=-18:TP=-2:LRA=11:print_format=json",
                 "-f", "null", "-").stderr.decode("utf-8", "replace")
    stats = json.loads(re.findall(r'\{\s*"input_i".*?\}', log, re.S)[-1])
    return float(stats["input_i"]), float(stats["input_tp"])


def save(path, pcm):
    with path.open("xb") as stream, wave.open(stream, "wb") as file:
        file.setparams((2, 2, RATE, 0, "NONE", "not compressed"))
        file.writeframes(pcm)


@lru_cache(maxsize=64)
def source_audio(path):
    wav = path.with_suffix(".wav")
    if not wav.exists():
        ffmpeg("-v", "error", "-n", "-i", path, "-ar", str(RATE), "-ac", "2", "-c:a", "pcm_s16le", wav)
    validate_audio(wav)
    raw = ffmpeg("-v", "error", "-i", wav, "-af", "highpass=f=82,lowpass=f=13500",
                 "-ac", "1", "-f", "f32le", "pipe:1").stdout
    return array("f", raw)


def arrange_interaction(add, name, variant):
    speed = (1, .956, 1.041)[variant]
    delta = (0, 13, -9)[variant]
    if name == "chest-open":
        add("latch", 0, 3, 224, 1, speed)
        add("wood", 53, 12, 118, .44, .77)
        add("lid", 132+delta, 18, 497, .53, .88*speed)
        add("hinge", 154+delta, 15, 530, .28, .79*speed, .07, 32)
        add("wood", 719+delta*3, 14, 220, .74, .89*speed)
        add("silver", 755+delta*3, 84, 175, .25, 1.14, -.13)
    elif name.startswith("fountain-") or name == "tower-renewal":
        # Łuk wody gaśnie wraz z opróżnieniem misy po jednej sekundzie.
        mana = name == "fountain-mana"
        well = name == "tower-renewal"
        add("spring", 0, 13, 420, .78, speed*(1.09 if mana else .91))
        add("waters", 38, 35, 864, .46, .78 if well else .96, -.09, 29)
        add("bubbles", 202+delta, 0, 313, .49, (.85, 1.06, .94)[variant], .15)
        add("drop", 724+delta, 2, 182, .26, speed, -.15)
        # Rezonans szkła pochodzi z uderzenia w kielich. Ma wyższy rejestr dla many.
        notes = (.30, .375, .45, .60) if well else (.45, .60, .75) if mana else (.20, .30, .40)
        for i, pitch in enumerate(notes):
            add("glass", 87+i*(184+delta), 1, 268, .36-i*.052, pitch, (-1)**i*.14, 18)
        add("chime", 262+delta, 0, 550, .14, .29 if mana else .19, -.04, 52)
    elif name.startswith("stairs-"):
        up = name == "stairs-up"
        times = (0, 246+delta, 477+delta) if up else (0, 213-delta, 460+delta)
        boots = ("boot", "stoneboot", "heel")
        for i, at in enumerate(times):
            pitch = (.89+i*.075 if up else 1.02-i*.085)*speed
            gain = (1.-.13*i if up else .74+.13*i)
            pan = .10*(-1)**i
            add(boots[(i+variant)%3], at, 0, 143, gain, pitch, pan, .55)
            add("stair", at+4, 65 if i == 1 else 664, 190, gain*.55, pitch, pan)
            add("cloth", at+38, 75, 186, .09, pitch, -pan, 12)
    elif name in ("merchant-buy", "merchant-sell"):
        # Przy kupnie najpierw słychać pieniądze na ladzie. Przy sprzedaży
        # przedmiot trafia na blat, po czym monety wpadają do sakiewki.
        buy = name == "merchant-buy"
        add("leather", 300+delta if buy else 0, 295, 187, .68, speed)
        for i, pitch in enumerate((1.17, .91) if buy else (.86, 1.02, 1.28)):
            add("silver", (0 if buy else 138)+i*(94+delta), 84, 140, .84-i*.1, pitch*speed, .11*(-1)**i, .75)
        add("coin", 25 if buy else 179, 2, 232, .36, .51*speed, -.08)
        if not buy:
            add("purse", 291+delta, 227, 202, .18, .54*speed, .08)
    elif name == "teleport-cast":
        # W obu scenach przejście trwa 900 ms. Wtedy wchodzi teleport-arrival.
        add("magic", 0, 0, 585, .32, .62*speed, .12, 8)
        add("rift", 2, 72, 754, .74, .84, -.08, 36)
        add("air", 203+delta, 58, 453, .92, .63, 0, 45)
        add("glass", 654+delta, 0, 210, .28, .36, .06, 23)
    elif name == "pause-hover":
        add("tick", 0, 0, 52, .78, .65*speed, 0, .45)
        add("wood", 2, 22, 65, .48, 1.26*speed, 0, 1)
        add("bead", 8+variant*2, 0, 44, .14, .52, 0, 1)
    else:
        raise KeyError(name)


def compose(source, name, variant, mix=MIX, arrange=arrange_interaction):
    duration, _, room = mix[name]
    frames = duration * 48
    stereo = array("d", [0.]) * (frames * 2)
    layers = []

    def add(stem, at, start, length, gain, rate=1., pan=0., attack=2):
        """Wytnij pojedynczy gest i zakotwicz go w czasie niezależnie od tempa."""
        path = source/(stem+".flac")
        data = source_audio(path)
        first = start*48
        count = min((duration-at)*48, int(length*48/rate), int((len(data)-first-1)/rate))
        clip = array("f")
        for i in range(count):
            x = first + i*rate
            j = int(x)
            fade = min(1., i/(attack*48), (count-1-i)/min(2600, count*.24))
            clip.append((data[j]+(data[j+1]-data[j])*(x-j))*fade)
        scale = gain/max(map(abs, clip))
        for i, sample in enumerate(clip):
            k = 2*(at*48+i)
            stereo[k] += scale*sample*(1-pan)
            stereo[k+1] += scale*sample*(1+pan)
        layers.append(dict(stem=stem, at=at, start=start, length=length, gain=gain, rate=rate, pan=pan, attack=attack))

    arrange(add, name, variant)

    # Krótkie, rozproszone odbicia. Wygaszenie ogranicza każdy efekt do jego wycinka.
    dry = stereo[:]
    for side in range(2):
        for j, ms in enumerate((23, 41, 72, 115, 163)):
            delay = 48*(ms+(5 if (side+j)%2 else 0))
            value = 0.
            for i in range(frames-delay):
                value += .39*(dry[2*i+side]-value)
                stereo[2*(i+delay)+side] += room*(.67**j)*value
    for i, value in enumerate(stereo):
        fade = min(1., (frames-1-i//2)/min(4200, frames*.24))
        stereo[i] = math.tanh(value*1.52)*fade
    return stereo, layers


def render(source, dest, mix=MIX, arrange=arrange_interaction):
    started = time.monotonic()
    dest.mkdir(parents=True, exist_ok=False)
    plan = {}
    reel = bytearray()
    for name, (_, target, _) in mix.items():
        for variant in range(3):
            key = name+("" if not variant else f"-v{variant+1}")
            data, layers = compose(source, name, variant, mix, arrange)
            pre = dest/(key+"-pre.wav")
            peak = max(map(abs, data))
            save(pre, array("h", (round(x*24000/peak) for x in data)))
            lufs, tp = measure(pre)
            gain = min(target-lufs, -3.3-tp)
            scale = 24000/peak * 10**(gain/20)
            samples = array("h", (round(x*scale) for x in data))
            plan[key] = dict(offset=len(reel)//4, frames=len(samples)//2, layers=layers,
                             LUFS=round(lufs+gain, 2), dBTP=round(tp+gain, 2))
            reel.extend(samples.tobytes())
            reel.extend(bytes(4*4800))
    save(dest/"reel.wav", reel)
    write_json(dest/"cuts.json", plan)
    write_json(dest/"render.json", dict(seconds=time.monotonic()-started,
                                        sources={p.stem: sha(p) for p in source.glob("*.flac")}))


def master(dest, log, project="Interakcje"):
    log.mkdir(exist_ok=True, parents=True)
    edit = process_audio({"inputs": [str(dest/"reel.wav")], "normalize_db": -3.2,
                          "output": str(dest/"master.wav"), "project": str(dest/(project+".aup3"))},
                         log, project.lower())
    write_json(log/"edit.json", edit)


def split(dest, log, mix=MIX):
    cuts = json.loads((dest/"cuts.json").read_text("utf-8"))
    validate_audio(dest/"master.wav")
    with wave.open(str(dest/"master.wav")) as audio:
        if audio.getnframes() != sum(c["frames"]+4800 for c in cuts.values()):
            raise ValueError("Zmiana długości po montażu")
        for key, cut in cuts.items():
            audio.setpos(cut["offset"])
            samples = array("h", audio.readframes(cut["frames"]))
            # Dithering eksportera nie może wprowadzić skoku na granicy wycinka.
            for i in range(48):
                for side in range(2):
                    for j in (2*i+side, -1-2*i-side):
                        samples[j] = round(samples[j]*i/48)
            path = dest/(key+".wav")
            save(path, samples)
            validate_audio(path)
            lufs, tp = measure(path)
            peak = max(map(abs, samples))
            rms = math.sqrt(sum(x*x for x in samples)/len(samples))/32768
            onset = next(i for i, x in enumerate(samples) if abs(x) > peak*.04)/96
            if (peak >= 32000 or tp > -2 or onset > 40 or not -31 < lufs < -15 or
                    abs(cut["LUFS"]-lufs) > 1 or any(samples[:2]+samples[-2:])):
                raise ValueError((key, peak, tp, lufs, onset))
            cut.update(LUFS=lufs, dBTP=tp, peak=peak, rms=round(rms, 6), onset_ms=round(onset, 2),
                       sha256=sha(path), pcm_sha256=hashlib.sha256(samples).hexdigest())
    if len(set(c["pcm_sha256"] for c in cuts.values())) != 3*len(mix):
        raise ValueError("Powtarzające się próbki")
    write_json(log/"delivery.json", cuts)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--no-audio", action="store_true", required=True)
    cli.add_argument("stage", choices=("render", "master", "split"))
    cli.add_argument("source", type=Path)
    cli.add_argument("dest", type=Path)
    cli.add_argument("log", type=Path)
    args = cli.parse_args()
    if args.stage == "render":
        render(args.source.resolve(), args.dest.resolve())
    elif args.stage == "master":
        master(args.dest.resolve(), args.log.resolve())
    else:
        split(args.dest.resolve(), args.log.resolve())
