"""Partytury pięciu krain Emberfall. LMMS 1.2.2 i Csound 6.18, wyłącznie render do pliku."""
import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import random
import shutil
import subprocess
import time
import wave
import xml.etree.ElementTree as ET

RATE = 48000
PRE = 16
HERE = Path(__file__).resolve().parent
ORCH = HERE/"realm_orchestra.orc"
AUDIO = Path("C:/AI2D/audio")
TOOLS = Path(os.environ["LOCALAPPDATA"])/"Programs/CodexAudio"
CS = TOOLS/"Csound-6.18.1/build/Release/csound.exe"
LMMS = TOOLS/"LMMS-1.2.2/lmms.exe"
TEMPLATE = AUDIO/"emberfall-suite-20261108/forest.mmp"

# Pierwsza nuta akordu to bas, kolejne to otwarte ułożenie strun od dołu do góry.
CHORDS = {
    "Dm": "D2 A3 D4 F4 A4 E5", "G": "G2 B3 D4 G4 A4 D5", "C": "C2 G3 C4 E4 G4 D5",
    "F": "F2 A3 C4 F4 A4 C5", "Am": "A2 C4 E4 A4 C5 E5", "Em": "E2 B3 E4 G4 B4 D5",
    "Bb": "Bb1 F3 Bb3 D4 F4 C5", "Ds": "D2 A3 D4 G4 A4 D5",
    "E": "E2 B3 E4 G#4 B4 E5", "E7": "E2 B3 D4 G#4 B4 D5",
    "FmE": "E2 A3 C4 F4 A4 C5", "Gm": "G2 D3 G3 Bb3 D4 G4",
    "Cm": "C2 G3 C4 Eb4 G4 D5", "Ab": "Ab1 Eb3 Ab3 C4 Eb4 Bb4",
    "Eb": "Eb2 Bb3 Eb4 G4 Bb4 F5", "Db": "Db2 Ab3 Db4 F4 Ab4 Eb5",
    "Fm": "F2 C3 F3 Ab3 C4 F4", "G7": "G1 D3 G3 B3 D4 F4",
    "Bm": "B1 F#3 B3 D4 F#4 C#5", "A": "A2 E3 A3 C#4 E4 B4",
    "D": "D2 A3 D4 F#4 A4 E5", "F#m": "F#2 C#3 F#3 A3 C#4 E4",
    "Cs": "C2 G3 C4 D4 G4 A4", "B": "B1 F#3 B3 D#4 F#4 B4",
    "Es": "E2 B3 E4 A4 B4 E5", "As": "A2 E3 A3 D4 E4 A4",
}
BOW, SHORT, HORN, HARP, OUD, FLUTE, REED, BELL, ICE, CHOIR, DUM, TAK, DEEP, DETAIL = range(1,15)


def note(token):
    return 12*(1+int(token[-1]))+"C D EF G A B".index(token[0])+{"":0,"#":1,"b":-1}[token[1:-1]]


def save(path, data):
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2), encoding="utf-8")


class Piece:
    def __init__(self, key, title, bpm, meter, form, seed, hall):
        self.key, self.title, self.bpm, self.meter = key, title, bpm, meter
        self.seed, self.rng, self.hall = seed, random.Random(seed), hall
        self.bar = meter[0]*4/meter[1]
        self.beat = 60/bpm
        self.chords = [list(map(note, CHORDS[k].split())) for k in form.split()]
        self.bars = len(self.chords)
        self.frames = round(self.bars*self.bar*self.beat*RATE)
        self.events = []
        self.backing = [[], [], []]

    def play(self, voice, bar, beat, pitch, length, volume, pan=.5):
        # Krótkie różnice czasu i siły uderzenia dotyczą muzyków, nie długości taktu.
        if isinstance(pitch, str):
            pitch = note(pitch)
        r = self.rng
        offset = r.uniform(-.009, .009) if voice < DUM else r.uniform(-.004, .004)
        t = (bar*self.bar+beat)*self.beat+offset
        duration = length*self.beat
        if voice == HARP:
            duration = 1.9+(72-pitch)*.024
        elif voice == OUD:
            duration = .41+min(.83, duration*1.08)
        elif voice in (BELL, ICE):
            duration = 6.6 if voice == BELL else 3.25
        elif voice in (DUM, TAK, DEEP):
            duration = {DUM:.65, TAK:.29, DEEP:1.55}[voice]
        if volume > 0:
            self.events.append((t, voice, duration, volume*r.uniform(.94, 1.05), pitch, pan, r.random()))

    def phrase(self, start, voice, pattern, vol, pan=.5, transpose=0):
        """Każdy takt zawiera zapis nut i długości w ćwierćnutach. Kropka oznacza pauzę."""
        for n, line in enumerate(pattern.split("|")):
            at = 0.
            for token in line.split():
                tone, _, beats = token.partition(":")
                length = float(beats or 1)
                if tone != ".":
                    self.play(voice, start+n, at, note(tone)+transpose, length*1.02,
                              vol*(1 if at == 0 else .88 if length >= .7 else .74), pan)
                at += length
            assert at <= self.bar+.001, (start+n, line, at)

    def air(self, b, strength, *, high=True):
        """Trzy niezależne głosy LMMS. Wysokie tony odpowiadają partii solowej."""
        p = self.chords[b]
        for layer, pitch, onset, fraction, level in [
                (0, p[1], .05, .96, 57), (0, p[3], .07, .85, 40),
                (1, p[0]+12, .03, .92, 48),
                (2, p[4]+12, self.bar*.64, .29, 34 if high else 0)]:
            if level:
                self.backing[layer].append((b*self.bar+onset, self.bar*fraction, pitch, round(level*strength)))

    def detail(self, b, time_in_bar, speed, vol, pan):
        self.play(DETAIL, b, time_in_bar, speed, 5/self.beat, vol, pan)


def forest():
    # 6/8. Dorycka seksta w odpowiedzi fletu, środkowa fraza przeniesiona do rożka.
    a = "Dm G C Dm F C G Ds "
    b = "F C G Am Dm Em G Dm "
    c = "Bb F C Dm G Am C Ds "
    q = Piece("forest", "Pod konarami", 81, (6,8), a+b+a+c+b+a, 15641, (.853, 7000))
    call = ("A4:.5 D5 F5:.5 E5:.5 D5:.5|B4:1.5 A4 G4:.5|G4:.5 C5 E5 G5:.5|F5:1.5 D5|"
            "A4:.5 C5 F5 E5:.5|D5:.5 E5:.5 C5:1.5|B4 D5:.5 A4 G4:.5|A4:2")
    answer = ("F5 A5:.5 G5:.5 F5|E5:1.5 C5 G4:.5|B4:.5 D5 G5:1.5|E5:2|"
              ".:.5 A4 D5 F5:.5|E5 G5:.5 B4:1.5|D5:1.5 B4:.5 A4:.5 G4:.5|A4:2")
    q.phrase(0, FLUTE, call, .065, .57)
    q.phrase(8, HARP, answer, .075, .69)
    q.phrase(16, FLUTE, call, .078, .54)
    q.phrase(24, HORN, "D4:2 F4|A4:1.5 C5|G4:2 E4|F4:2|G4:1.5 D4|E4:2 A3|C4:1.5 E4:1.5|D4:2.5", .058, .40)
    q.phrase(32, FLUTE, answer, .085, .54)
    q.phrase(40, HARP, call, .058, .60)
    q.phrase(44, FLUTE, "C5 A4:.5 F4:1.5|G4 C5 E5|D5:1.5 B4|A4:1.5", .053, .59)
    for i, p in enumerate(q.chords):
        strength = [.72, .62, .91, .74, 1, .6][i//8]
        q.air(i, strength, high=i%4 == 2)
        q.play(BOW, i, 0, p[0]+12, 3.18, .066*strength, .40)
        if 8 <= i < 40:
            q.play(BOW, i, .06, p[2], 2.92, .048*strength, .63)
        figure = [(1,2,4,3,2,1), (2,4,3,2,1,3), (1,3,2,4,3,2)][i%3]
        for j, k in enumerate(figure):
            if (i%4 == 3 and j >= 4) or (i//8 in (1,5) and j%2):
                continue
            q.play(HARP, i, j/2, p[k], .5, (.108 if j%3 == 0 else .071)*strength, .27+.04*k)
        if 12 <= i < 39 and i%8 != 7:
            q.play(DUM, i, 0, "D2", .5, .070, .46)
            q.play(TAK, i, 1.5, "A3", .25, .026, .65)
            if i%2:
                q.play(TAK, i, 2.51, "D4", .25, .016, .34)
        if i%8 in (2, 6):
            q.detail(i, 1.02, .87+.05*(i%3), .34, .78 if i%8 == 2 else .21)
    return q


def desert():
    a = "E F E E7 Am G F E "
    b = "Am Am G F Dm Am FmE E "
    c = "C G Dm Am F Dm FmE E7 "
    q = Piece("desert", "Ślad karawany", 96, (4,4), a+b+a+c+b, 41335, (.798, 6350))
    hook = ("E4:.75 F4:.25 G#4 A4:.5 B4:.5 G#4|A4:1.5 G#4:.25 A4:.25 F4 C4|"
            "E4:.5 G#4:.5 B4 E5:.75 D5:.25 B4|G#4:1.5 F4:.5 E4:1.5|"
            "A4:.5 B4:.5 C5 E5 D5:.5 C5:.5|B4 G4:.5 A4:.5 D5:1.5|"
            "C5 A4 F4:.75 E4:.25 F4|G#4 B4:.5 G#4:.5 E4:1.5")
    wind = ("A4:1.5 E5:1.5 D5:.5 C5:.5|B4:.5 C5:.5 A4:2|G4 D5 B4:1.5 A4:.5|"
            "A4:2 F4|D4:.5 F4:.5 A4 C5:1.5 A4:.5|E5:1.5 C5 B4:.5 A4|"
            "F4 C5:.5 B4:.5 A4 F4|G#4:1.5 F4:.25 G#4:.25 E4:1.5")
    q.phrase(0, OUD, hook, .101, .42)
    q.phrase(8, REED, wind, .066, .6)
    q.phrase(16, REED, hook, .074, .57)
    q.phrase(24, OUD, "C5 G4 E4:.5 G4:.5 C5|D5:1.5 B4:.5 G4 D4|F4 A4 D5 C5|B4:.5 C5:.5 A4:2|"
             "A4 C5 F5:.5 E5:.5 C5|D5:1.5 A4:.5 F4 D4|E4 F4:.5 A4:.5 C5:1.5|B4 G#4:.5 F4:.5 E4", .11, .38)
    q.phrase(32, OUD, wind, .105, .52)
    q.phrase(34, FLUTE, "D5:2 B4|C5:2 A4|F5 E5 D5:1.5|C5:1.5 B4 A4|A4:2 F4|E4:2", .045, .72)
    for i, p in enumerate(q.chords):
        q.air(i, .75 if i < 32 else .55, high=False)
        q.play(BOW, i, 0, p[0]+12, 4.1, .042, .53)
        q.play(OUD, i, .03, p[0]+12, 1, .121, .38)
        for t, k in ((.75,1), (1.5,2), (2,1), (2.76,3), (3.5,2)):
            if (i%4 == 3 and t > 2) or (24 <= i < 28 and k == 1):
                continue
            q.play(OUD, i, t, p[k], .32, .054 if t%1 else .083, .62)
        if i%4 == 3:
            for j in range(4):
                q.play(OUD, i, 3+j*.24, p[1+j%2], .16, .036+j*.009, .31)
        if i in (0, 7, 23, 24, 25, 39):
            continue
        for beat, voice, level in [(0,DUM,.136),(.76,TAK,.04),(1.5,DUM,.093),(2,TAK,.055),(3.25,TAK,.052)]:
            q.play(voice, i, beat, 40 if voice == DUM else 57+i%2, .5, level, .55)
        for j in range(4):
            q.detail(i, .39+j, .81+.06*((i+j)%4), .155 if j%2 else .09, .25 if j%2 else .69)
    return q

def volcano():
    a = "Cm Cm Ab Gm Cm Eb Db G7 "
    b = "Ab Fm Cm Gm Ab Bb Db G7 "
    c = "Eb Bb Cm Cm Fm Ab Gm G7 "
    q = Piece("volcano", "Serce kuźni", 108, (4,4), a+b+a+c+b+a, 21479, (.861, 4900))
    horn = ("C3:1.5 G3:1.5 C4|Eb4:2 D4 C4|Ab3 Eb4:1.5 C4:1.5|Bb3:2 G3|"
            "C4:1.5 G3:.5 C4 Eb4|G4:2 F4 Eb4|Db4:1.5 Ab3:1.5 F3|G3:2 B3")
    rise = ("C4:2 Eb4:1.5|F4 C4:2 Ab3|G3:1.5 C4 G3:.5 Eb3|D3:2 G3|"
            "Ab3 C4 Eb4:2|F4:1.5 D4:1.5 Bb3|Ab3:1.5 Db4 F4:1.5|D4:2 B3:1.5")
    q.phrase(0, HORN, horn, .059, .45)
    q.phrase(8, CHOIR, rise, .068, .56)
    q.phrase(16, HORN, horn, .088, .40)
    q.phrase(24, BOW, "Bb3:2 G3|F3:2 Bb3:2|C4:2 Eb4:2|D4:1.5 C4:1.5|Ab3:3|C4:2 Eb4:2|D4:2 G3|B3:3", .076, .64)
    q.phrase(32, HORN, rise, .087, .54)
    q.phrase(40, HORN, horn, .069, .47)
    for i, p in enumerate(q.chords):
        level = [.7,.85,1,.48,1,.81][i//8]
        q.air(i, level*.81, high=False)
        q.play(BOW, i, 0, p[0]+12, 4.18, .074, .62)
        if i >= 8:
            q.play(CHOIR, i, .06, p[2], 4.1, .055*level, .36)
        if 24 <= i < 28 or i == 47:
            q.play(BELL, i, 0, p[0]+24, 4, .041, .7)
            continue
        for j, at in enumerate([0,.5,1,1.5,2,2.5,3,3.5]):
            if j in (0,3,6):
                q.play(SHORT, i, at, p[0]+12, .76, .135*level, .37)
                q.play(SHORT, i, at+.01, p[0]+19, .74, .084*level, .69)
            elif (8 <= i < 24 or 30 <= i < 44) and (i%2 or j not in (2,7)):
                q.play(SHORT, i, at, p[2 if j in (4,7) else 1], .45, .058*level, .27)
        if i%4 != 3:
            q.play(DEEP, i, 0, "C2", 1, .164*level, .51)
            q.play(DUM, i, 1.5, "G2", 1, .095*level, .36)
            q.play(DEEP, i, 3, "D2", 1, .104*level, .59)
        else:
            for j in range(5):
                q.play(DUM, i, 2+j*.39, 43-j, .5, (.051+.012*j)*level, .32+j*.09)
        if i%4 == 0 or (32 <= i < 40 and i%2 == 0):
            q.detail(i, 0, .56+i%3*.045, .19, .67)
        if i%8 == 6:
            q.play(BELL, i, 0, "Db4", 6, .052, .33)
    return q


def marsh():
    a = "Am Em F Ds Dm Am Es E "
    b = "Dm Am C Em F Dm Es E "
    c = "F G Am Em Dm Bb Es E "
    q = Piece("marsh", "Zatopiona dzwonnica", 60, (3,4), a+b+a+c+b, 28193, (.915, 4120))
    lament = ("|B3:1.5 E4:.5 G4|A4:1.5 G4:.5 F4|D4:2.5|. E4 F4|E4:1.5 C4|B3:2|")
    reply = ("A3 D4:1.5|E4:2 C4|C4:1.5 G3:1.5|B3:2|. A3:.5 C4 F4:.5|E4:.5 D4:2|A3:2 B3|E3:2")
    q.phrase(0, REED, lament, .043, .45)
    q.phrase(8, BOW, reply, .061, .66)
    q.phrase(16, CHOIR, lament, .071, .38, 12)
    q.phrase(24, REED, "A3 C4 A3|D4:2 G3|E4:1.5 C4 A3:.5|B3:2|D4 F4 A4|Bb4:1.5 F4|E4:1.5 B3|G#3:2", .054, .51)
    q.phrase(32, REED, reply, .040, .41)
    for i, p in enumerate(q.chords):
        level = [.65, .82, .76, .95, .63][i//8]
        q.air(i, level, high=False)
        q.play(BOW, i, 0, p[0]+12, 3.19, .068*level, .47)
        q.play(CHOIR, i, .11, p[1], 3.29, .047*level, .69)
        if 8 <= i < 32:
            q.play(BOW, i, .47, p[3], 2.71, .029*level, .26)
        if i%8 in (0, 3, 6):
            q.play(BELL, i, .0, p[2], 7, .071, .38 if i%2 else .63)
            q.play(BELL, i, 1.72, p[2]+12, 5, .020, .29)
        if i%2 == 1:
            q.play(HARP, i, .52, p[1], .5, .043, .34)
            q.play(HARP, i, 1.55, p[3], .5, .032, .72)
        if i%4 == 2:
            q.detail(i, 2.13, .70 if i%8 == 2 else .84, .060, .19 if i%8 == 2 else .82)
        if i in (6, 9, 14, 22, 24, 29, 30, 34):
            q.play(DEEP, i, 0, "A1", 1, .067, .53)
            q.play(DUM, i, .63, "E2", 1, .035, .47)
    return q


def ridge():
    a = "G D Em C G Bm Cs D "
    b = "Em D G A Bm F#m G D "
    c = "C G Am Em C Em As D "
    q = Piece("ridge", "Światło zaćmienia", 80, (4,4), a+b+c+b+a, 19357, (.896, 8100))
    snow = ("D5:.5 G5 B5:.5 A5 G5|F#5:1.5 E5:.5 D5:1.5|B4:.5 E5 G5:.5 B5:1.5|G5:1.5 E5 D5|"
            "D5 G5 A5 B5|F#5:1.5 D5 B4:1.5|E5 G5 D6:1.5 C6:.5|A5:2 D5")
    skyline = ("B3 E4:1.5 G4 B4:.5|A4:2 F#4 D4|G4:2 B4:1.5|C#5:2 A4:2|"
               "B4:1.5 F#4:1.5 D4|C#4:1.5 A3:1.5 F#3|B3 D4 G4:2|F#4:2 D4")
    q.phrase(0, ICE, snow, .063, .61)
    q.phrase(8, HORN, skyline, .060, .42)
    q.phrase(16, CHOIR, "E4:2 G4:2|D5:3|C5:2 B4 A4|G4:2 E4:2|E4 G4 C5:2|B4:3|A4:2 D4:2|F#4:3", .078, .54)
    q.phrase(24, HORN, skyline, .069, .42)
    q.phrase(32, FLUTE, snow, .058, .55, -12)
    for i, p in enumerate(q.chords):
        level = [.67, .78, .82, .97, .68][i//8]
        q.air(i, level, high=i%4 == 2)
        q.play(BOW, i, 0, p[0]+12, 4.23, .066*level, .50)
        q.play(CHOIR, i, .07, p[2], 4.16, .066*level, .68)
        if 8 <= i < 36:
            q.play(CHOIR, i, .08, p[3], 4.25, .048*level, .29)
            q.play(BOW, i, .18, p[1], 3.69, .031*level, .64)
        if 8 <= i < 16 or 24 <= i < 32:
            q.play(DEEP, i, 0, "G1", 1, .063, .48)
            q.play(ICE, i, 2.5, p[3]+12, 1, .040, .25)
            q.play(ICE, i, 3.5, p[2]+12, 1, .031, .76)
        if i%8 == 7:
            q.detail(i, .34, .70+i%3*.05, .068, .7)
        for j, k in enumerate([1, 2, 3, 4, 3, 2]):
            if (i%4 == 3 and j >= 3) or (i < 8 and j%2):
                continue
            q.play(HARP, i, j*2/3, p[k], .5, (.075-.003*j)*level, .31+.057*k)
    return q


PIECES = {fn.__name__:fn for fn in (forest, desert, volcano, marsh, ridge)}


def arrange(q, d):
    # Wykorzystujemy wyłącznie ustawienia instrumentów z projektu gry. Wszystkie nuty są nowe.
    mmp = ET.parse(TEMPLATE)
    mmp.find("head").attrib.update(bpm=str(q.bpm), mastervol="56", timesig_numerator=str(q.meter[0]),
                                   timesig_denominator=str(q.meter[1]))
    container = mmp.find("song/trackcontainer")
    for i, track in enumerate(list(container)):
        if i not in (0, 3, 5):
            container.remove(track)
            continue
        layer = (0, 3, 5).index(i)
        name = ["Altówki", "Podstawa", "Świetliki"][layer]
        track.set("name", name)
        inst = track.find("instrumenttrack")
        inst.set("vol", ["23", "17", "12"][layer])
        osc = inst.find(".//tripleoscillator")
        osc.attrib.update(wavetype0="1", wavetype1="0", wavetype2="0", modalgo1="2", modalgo2="2",
                          coarse0="0", coarse1="0", coarse2="12", finel0="-5", finer0="4", finel1="3", finer1="-4")
        inst.find("eldata").set("fcut", ["2050", "990", "3800"][layer])
        pattern = track.find("pattern")
        pattern.clear()
        pattern.attrib.update(name=name, type="1", pos="0", steps=str(int(q.bar*4)), len=str(round(3*q.bars*q.bar*48)))
        for cycle in range(3):
            for beat, length, pitch, velocity in q.backing[layer]:
                ET.SubElement(pattern, "note", key=str(pitch-12), len=str(round(length*48)),
                              pos=str(round((beat+cycle*q.bars*q.bar)*48)), vol=str(velocity), pan="0")
    ET.indent(mmp)
    mmp.write(d/"chords.mmp", encoding="utf-8", xml_declaration=True)
    save(d/"score.json", vars(q) | {"rng":None})

def silent(d, label, args):
    begin = time.monotonic()
    env = os.environ.copy()
    env["PATH"] = str(Path(args[0]).parent)+os.pathsep+env["PATH"]
    with (d/(label+".log")).open("wb") as log:
        proc = subprocess.run([str(x) for x in args], cwd=d, env=env, stdin=subprocess.DEVNULL,
                              stdout=log, stderr=subprocess.STDOUT, creationflags=subprocess.CREATE_NO_WINDOW,
                              timeout=240, check=True)
    return round(time.monotonic()-begin, 3)


def render(q, d):
    from array import array
    d.mkdir(exist_ok=False)
    arrange(q, d)
    seconds = q.frames/RATE
    shutil.copyfile(d.parent/(q.key+"-detail.wav"), d/"detail.wav")
    # Oddzielna konfiguracja wyłącznie dla AudioDummy.
    (d/"dummy.xml").write_text('<lmms version="1.2.2"><mixer audiodev="dummy" framesperaudiobuffer="512"/>'
                               '<midi client="dummy"/></lmms>', encoding="utf-8")
    timers = {}
    timers["lmms"] = silent(d, "lmms", [LMMS,"--config",d/"dummy.xml","--render",d/"chords.mmp",
                                       "--output",d/"lmms.wav","--samplerate","48000"])
    with wave.open(str(d/"lmms.wav")) as audio:
        if audio.getparams()[:3] != (2,2,RATE) or audio.getnframes() < q.frames*2+RATE:
            raise ValueError(audio.getparams())
        audio.setpos(q.frames)
        sample = array("h",audio.readframes(RATE*12))
        rms = math.sqrt(sum(x*x for x in sample)/len(sample))/32768
        if not .0001 < rms < .45 or max(map(abs,sample)) >= 32767:
            raise ValueError(("LMMS",rms))
    # Ogony instrumentów i pogłosu z poprzedniego obiegu oraz 1 s wspólna na łączenie.
    score = []
    for t, inst, length, amp, pitch, pan, colour in sorted(q.events):
        for loop in (-1, 0, 1):
            start = PRE+t+seconds*loop
            if 0 <= start < PRE+seconds+1:
                score.append(f"i {inst} {start:.8f} {length:.7f} {amp:.7f} {pitch} {pan:.4f} {colour:.6f}")
    duration = PRE+seconds+1
    score.append(f"i 20 0 {duration:.8f} {.018/rms:.7f} {seconds-PRE:.8f}")
    score.append(f"i 99 0 {duration:.8f} {q.hall[0]} {q.hall[1]}")
    score.append(f"e {duration:.8f}")
    orchestra = ORCH.read_text("utf-8").replace("seed 579241", "seed "+str(q.seed))
    csd = ("<CsoundSynthesizer>\n<CsOptions>\n-d -m0 -+rtaudio=null -+rtmidi=null\n</CsOptions>\n"
           "<CsInstruments>\n"+orchestra+"\n</CsInstruments>\n<CsScore>\n"+"\n".join(score)+
           "\n</CsScore>\n</CsoundSynthesizer>\n")
    (d/"orchestra.csd").write_text(csd, encoding="utf-8")
    timers["csound"] = silent(d,"csound",[CS,"-+rtaudio=null","-+rtmidi=null","-W","-f","-o","wide.wav","orchestra.csd"])
    # Połącz T+0..T+0.85 z 0..0.85, zachowując dokładnie T ramek, bez zaników do ciszy.
    pad = round(RATE*.85)
    start, end = PRE*RATE, PRE*RATE+q.frames
    fc = (f"[0:a]asplit=2[head][end];[head]atrim=start_sample={start}:end_sample={end},asetpts=PTS-STARTPTS[a];"
          f"[end]atrim=start_sample={end}:end_sample={end+pad},asetpts=PTS-STARTPTS[b];"
          f"[b][a]acrossfade=ns={pad}:c1=hsin:c2=hsin,volume=1.14[out]")
    timers["join"] = silent(d,"join",["ffmpeg","-v","error","-nostdin","-n","-i","wide.wav","-filter_complex",fc,
                                     "-map","[out]","-c:a","pcm_s16le","cycle.wav"])
    with wave.open(str(d/"cycle.wav")) as f:
        assert f.getnframes() == q.frames, f.getparams()
        peak = 0
        while raw := f.readframes(RATE):
            peak = max(peak,max(map(abs,array("h",raw))))
        assert 1000 < peak < 32767, peak
    save(d/"render.json", dict(seconds=seconds, frames=q.frames, timers=timers, lmms_rms=rms,
                                peak=peak/32768, notes=len(q.events)+sum(map(len,q.backing)), audio_played=False))
    print(q.title, timers, "frames", q.frames, "peak", peak, flush=True)


def finish(q, d, reports):
    """Przetwarzanie jest jednokrotne. Nie ponawiaj operacji Audacity po przekroczeniu czasu."""
    from media_pipeline import process_audio
    from audio_tools import deliver_music, loudness
    dest = reports/q.key
    dest.mkdir(parents=True, exist_ok=False)
    started = time.monotonic()
    edit = process_audio({"inputs":[str(d/"cycle.wav")], "normalize_db":-3,
                          "output":str(d/(q.key+"-edited.wav")),
                          "project":str(d/("Emberfall-"+q.key+".aup3"))}, dest, "edit")
    assert edit["status"] == "PASS" and edit["wav"]["frames"] == q.frames
    save(dest/"edit.json", edit)
    timer = time.monotonic()
    loop = deliver_music(edit["output"], d/(q.key+".wav"), target_lufs=-16.5, seam_ms=1.5)
    assert loop["frames"] == q.frames == loop["ogg_decode_frames"]
    ogg = loudness(loop["ogg"],dest/"meter-ogg.log")
    save(dest/"master.json", dict(loop=loop, ogg=ogg, edit_seconds=round(timer-started,3),
                                  encode_and_meter_seconds=round(time.monotonic()-timer,3)))
    print(q.key,ogg["input_i"],ogg["input_tp"],loop["ogg_seam_jump"],flush=True)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--no-audio", action="store_true", required=True)
    cli.add_argument("--finish", type=Path, help="Katalog raportów do obróbki gotowych renderów")
    cli.add_argument("directory", type=Path)
    cli.add_argument("realms", nargs="*", default=list(PIECES))
    args = cli.parse_args()
    pieces = [PIECES[k]() for k in args.realms]
    for piece in pieces:
        directory = args.directory.resolve()/piece.key
        if args.finish:
            finish(piece, directory, args.finish.resolve())
        else:
            render(piece, directory)
