"""Nowe głosy przeciwników. Csound 6.18, jedno AUP3, osobne WAV do gry."""
from array import array
import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import random
import subprocess
import time
import wave

SR = 48000
CSOUND = Path(os.environ["LOCALAPPDATA"])/"Programs/CodexAudio/Csound-6.18.1/build/Release/csound.exe"
ORC = Path(__file__).with_suffix(".orc")
# Częstotliwości tonu krtani i rezonansu, masa kontaktu, barwa faktury, prędkość nagrania
TIMBRE = {
    "jackal": (277, 785, 127, 1850, .87),
    "glass-reaper": (121, 627, 168, 3190, .77),
    "peat-toad": (80, 373, 88, 680, .68),
    "marsh-leech": (160, 555, 106, 1520, .80),
    "reed-wisp": (334, 872, 192, 2480, .77),
    "bell-keeper": (58, 287, 65, 530, .72),
    "slate-ibex": (201, 686, 91, 1470, .84),
    "eclipse-moth": (353, 1455, 151, 2430, .63),
    "copper-owl": (226, 711, 121, 890, .86),
    "frost-lynx": (208, 589, 95, 1550, .81),
    "shard-hedgehog": (305, 1196, 148, 2850, .71),
}
# Długość, najniższa składowa, początek i koniec świstu, prędkość, poziom szczytowy
SPECIAL = {
    "boar-rush": (.84, 99, 460, 163, .87, -6.5),
    "guardian-throw": (.69, 82, 360, 1320, .89, -6.3),
    "guardian-crash": (.92, 63, 850, 210, .79, -6.2),
    "dune-prison": (1.72, 81, 390, 1960, .76, -6.7),
    "varkhor-eruption": (1.07, 60, 106, 549, .76, -6.2),
    "varkhor-fissure": (.74, 73, 1253, 280, .74, -7.9),
    "bell-keeper-toll": (2.18, 74, 153, 85, .69, -6.0),
    "bell-keeper-roots": (1.37, 97, 1170, 360, .72, -6.5),
    "slate-ibex-rush": (.77, 134, 802, 239, .95, -6.5),
    "frost-lynx-pounce": (.69, 114, 391, 2103, .92, -6.5),
    "eclipse-moth-pollen": (1.09, 190, 3420, 1200, .71, -7.2),
    "shard-hedgehog-volley": (.95, 176, 2020, 4370, 1.01, -7.4),
    "copper-owl-storm": (1.48, 113, 286, 1710, .85, -6.0),
    "copper-owl-vortex": (1.28, 132, 182, 683, 1., -12.8),
    "copper-owl-stagger": (.74, 152, 720, 1940, .88, -7.3),
    "imp-burst": (.68, 78, 815, 157, .96, -8.2),
    "wraith-burst": (.75, 181, 2400, 650, .63, -8.0),
}
PITCH = (1, .937, 1.057)


def dump(path, obj):
    path.write_text(json.dumps(obj, indent=2, ensure_ascii=False), encoding="utf-8")


def sha(path):
    with open(path, "rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def read_pcm(path):
    with wave.open(str(path)) as f:
        assert f.getparams()[:3] == (2, 2, SR)
        samples = array("h", f.readframes(f.getnframes()))
        assert len(samples) == 2*f.getnframes()
        return samples


def write_pcm(path, samples):
    with path.open("xb") as file, wave.open(file, "wb") as stream:
        stream.setparams((2, 2, SR, 0, "NONE", "not compressed"))
        stream.writeframes(samples.tobytes())


def sources(folder):
    result = {}
    dest = folder/"source"
    dest.mkdir(exist_ok=True)
    for row in map(json.loads, (folder/"stable-audio.jsonl").read_text(encoding="utf-8-sig").splitlines()):
        f = Path(row["path"])
        key = row["key"]
        assert row["status"] == "completed" and key not in result and row["size"] == f.stat().st_size
        wav = dest/(key+".wav")
        if not wav.exists():
            subprocess.run(["ffmpeg","-v","error","-nostdin","-n","-i",f,"-ar","48000","-ac","2",
                            "-c:a","pcm_s16le",wav],check=True,capture_output=True,creationflags=subprocess.CREATE_NO_WINDOW)
        x = read_pcm(wav)
        peak = max(map(abs,x))
        # Okna 5 ms. Przygotuj naturalny początek transjentu bez ciszy z modelu.
        rms = [math.sqrt(sum(v*v for v in x[i:i+480])/480) for i in range(0,len(x),480)]
        loud = max(rms)
        assert peak < 32767 and loud > 5
        start = next(i for i,v in enumerate(rms) if v >= loud*.087)
        last = max(i for i,v in enumerate(rms) if v >= loud*.062)
        result[key] = dict(onset=max(0,start*.005-.004), tail=last*.005, loud=loud/32768,
                           frames=len(x)//2, peak=peak/32768, sha256=sha(f), wav_sha256=sha(wav),
                           graph=str(folder/(key+".json")), prompt_id=row["prompt_id"])
    return result


def make_clip(name, variant, bank, offset):
    rng = random.Random(83571+variant*17+sum((i+1)*ord(c) for i,c in enumerate(name)))
    pitch = PITCH[variant]
    score, stems = [], []
    special = name in SPECIAL
    species, role = name.rsplit("-",1)
    if special:
        length, mass, colour, end, rate, target = SPECIAL[name]
    else:
        voice, mouth, mass, colour, rate = TIMBRE[species]
        length, target = {"attack":(.56,-7.3), "hit":(.37,-8.7), "dying":(1.34,-5.1), "fall":(.56,-9.6)}[role]
        if species == "bell-keeper":
            length *= 1.26
        if role in ("hit","fall"):
            rate = max(rate,.87)
        if role == "dying":
            # Zostaw cały lament wraz z zejściem tonu, niezależnie od długości upadku.
            length = min(1.92,max(length,(bank[name]["tail"]-bank[name]["onset"])/rate+.18))
    length = round(length/(1 if name=="copper-owl-vortex" else pitch)*SR/16)*16/SR

    def add(instr, start, dur, *args):
        span = min(dur, length-start)
        if span > .012:
            fields = " ".join(f"{p:.7f}" if isinstance(p,float) else str(p) for p in args)
            score.append(f"i {instr} {offset+start:.8f} {span:.8f} {fields}")

    def sample(key, speed, level, start=0, low=77, high=10300, skip=0):
        meta = bank[key]
        stems.append(key)
        # Poziom aktywnego fragmentu zamiast ciszy na początku i końcu.
        gain = min(.22*level/meta["loud"],1.85*level/meta["peak"])
        add(1,start,length-start,'"source/'+key+'.wav"',meta["onset"]+skip,
            speed*pitch,gain,low,high*rng.uniform(.90,1.015),length*.19)

    def knock(t, frequency, level, dur=.185):
        add(2,t,dur,frequency*pitch*rng.uniform(.95,1.05),level,colour*rng.uniform(.85,1.15),rng.uniform(.42,.58))

    def air(t, dur, f1, f2, gain, roll=5, attack=.13):
        add(3,t,dur,f1*pitch,f2*pitch,gain,rng.uniform(.39,.61),.83,roll*pitch,attack)

    def ring(t, hz, level, dur):
        for factor,amount,tail in [(1,1,1),(2.017,.44,.74),(2.419,.28,.46),(3.153,.29,.36),(4.17,.19,.28)]:
            add(5,t,dur*tail,hz*factor*pitch,level*amount,rng.uniform(.40,.60))

    # Mniejsze i wyższe głosy dostają dodatkową, niższą warstwę akustyczną.
    source = name+"-alt" if name in {"eclipse-moth-dying","shard-hedgehog-dying","reed-wisp-attack","imp-burst","copper-owl-vortex"} else name
    if name == "copper-owl-vortex":
        sample(source,.91,.42,low=55,skip=(.06,.27,.12)[variant])
        sample(name,.75,.19,skip=(0,.57,.97)[variant])
    else:
        sample(source,rate,1,high=7800 if name in ("jackal-dying","dune-prison") else 11300)

    if not special:
        if role=="hit":
            knock(0,mass*1.25,.25)
            air(.012,.17,colour*1.1,colour*.5,.31)
        elif role=="attack":
            air(0,length*.76,colour*.52,colour*1.18,.40,7,.21)
            knock(.014,mass,.137)
        elif role=="fall":
            knock(.002,mass,.255,.29)
            knock(.103+variant*.011,mass*1.38,.073)
            air(.016,length*.74,colour,colour*.26,.29)
        else:
            air(.01,length*.95,colour*.72,colour*.32,.155,6,.17)
        if role!="fall":
            v = voice*pitch*(1.14 if role=="hit" else 1)
            add(4,.003,length*(.94 if role=="dying" else .70),v,v*(.52 if role=="dying" else .91),
                mouth*pitch,.14 if role=="dying" else .074,24 if species=="peat-toad" else rng.uniform(7,14))
        if species=="glass-reaper":
            ring(.009,925,.037,length)
            if role in ("fall","dying"):
                for j in range(6):
                    ring(.025+j*.053, rng.uniform(1170,2220),.014/(1+j*.21),.205)
        elif species=="bell-keeper":
            ring(.04,171,.034 if role=="dying" else .019,length*.91)
            if role=="fall":knock(.22,75,.16,.34)
        elif species=="eclipse-moth":
            for j in range(3 if role!="dying" else 6):
                t=.012+.067*j+.011*j*j
                air(t,.116,1500,3020,.23/(1+.2*j),14)
                if role=="dying" and j in (2,4):sample(source,.54-.038*j,.43,t,high=6200)
        elif species=="shard-hedgehog":
            for j in range(3+variant):
                ring(.016+j*.055,1390+rng.random()*781,.019,.21)
        elif species in ("marsh-leech","peat-toad","reed-wisp"):
            for j in range(3):
                knock(.018+.057*j+variant*.009,mass*(1.3+rng.random()*2),.083/(1+.23*j),.078)
            if species=="reed-wisp":air(.03,length*.82,1080,330,.3)
        elif species=="jackal" and role=="dying":
            sample("jackal-dying-alt",.8,.52)
        elif species=="slate-ibex":
            knock(.065,mass*1.67,.113,.124)
            if role=="fall":air(.048,.41,1430,510,.31)
        elif species=="copper-owl":
            ring(.016,524,.023,length)
            air(.06,.3,660,220,.265)
        elif species=="frost-lynx" and role in ("attack","dying"):
            air(.024,length*.67,1537,619,.32,16)
    elif name=="bell-keeper-toll":
        ring(.002,132,.218,2.13)
        ring(.004,65,.090,1.65)
        knock(0,164,.18,.32)
        sample(name+"-alt",.53,.39)
    elif name=="bell-keeper-roots":
        sample(name+"-alt",.59,.78)
        for t in (0,.105,.27,.45,.52,.86):
            knock(t,mass*rng.uniform(1,2.4),.15,.22)
        air(.01,1.08,750,182,.47,13)
    elif name in ("boar-rush","slate-ibex-rush"):
        for j,t in enumerate((0,.09,.181,.306,.38,.47,.57)):
            knock(t,mass*(1.32 if j%2 else 1),.177 if not j%2 else .098,.165)
        air(.027,.62,colour,end,.35)
    elif name=="shard-hedgehog-volley":
        for j in range(5):
            t=.012+j*.036
            ring(t,930+184*j,.04,.32)
            air(t,.286,colour,end,.3)
    elif name=="copper-owl-vortex":
        air(0,length,colour,end,.36,2.5,.28)
        air(.06,length-.06,1230,178,.31,3.8,.4)
    elif name=="copper-owl-storm":
        for j in range(7):
            air(j*.172,.22,480,172,.41,4,.27)
        air(.052,1.34,colour,end,.24,2.75,.48)
    elif name=="copper-owl-stagger":
        ring(.003,333,.08,length)
        knock(0,mass,.179)
    elif name=="eclipse-moth-pollen":
        for t in (0,.15,.3):
            air(t,.31,colour,end,.39,11)
        ring(.115,1513,.019,.83)
    else:
        knock(0,mass,.15 if name=="dune-prison" else .229,.3)
        air(.006,length*.90,colour,end,.42,7,.27)
        if name in ("guardian-crash","varkhor-fissure","dune-prison"):
            for j in range(7):
                knock(.06+j*.068,mass*rng.uniform(1.2,3.8),.098/(1+.28*j),.142)
        if name=="varkhor-eruption":
            air(0,.94,102,267,.41,4,.73)
        if name=="imp-burst":
            sample(name,.79,.52)
    return score, dict(start=round(offset*SR), frames=round(length*SR), level=target, key=name,
                       variant=variant+1, inputs=sorted(set(stems)))

def name_of(row):
    return row["key"]+("" if row["variant"]==1 else "-v"+str(row["variant"]))


def render(folder, out):
    src = sources(folder)
    names = json.loads((folder/"additional-cues.json").read_text(encoding="utf-8"))
    dump(out/"sources.json",src)
    notes, index, frame = [], [], 4800
    for name in names.values():
        for variant in range(3):
            events, row = make_clip(name,variant,src,frame/SR)
            notes.extend(events)
            index.append(row)
            frame += row["frames"]+7200
    notes.append(f"i 99 0 {frame/SR:.8f}")
    orchestra = ORC.read_text(encoding="utf-8")
    csd = ("<CsoundSynthesizer>\n<CsOptions>\n-d -m0 -+rtaudio=null -+rtmidi=null\n</CsOptions>\n"
           "<CsInstruments>\n"+orchestra+"\n</CsInstruments>\n<CsScore>\n"+"\n".join(notes)+
           "\ne\n</CsScore>\n</CsoundSynthesizer>\n")
    for f in ("enemy-reel.csd","raw.wav","mix.wav"):
        if (folder/f).exists():
            raise FileExistsError(folder/f)
    (folder/"enemy-reel.csd").write_text(csd,encoding="utf-8")
    t = time.monotonic()
    with (out/"csound.log").open("wb") as log:
        subprocess.run([CSOUND,"-d","-m0","-+rtaudio=null","-+rtmidi=null","-W","-s","-o",
                        "raw.wav","enemy-reel.csd"],cwd=folder,stdout=log,stderr=subprocess.STDOUT,
                        creationflags=subprocess.CREATE_NO_WINDOW,timeout=240,check=True)
    elapsed = time.monotonic()-t
    reel = read_pcm(folder/"raw.wav")
    for row in index:
        start, size = 2*row["start"], 2*row["frames"]
        region = reel[start:start+size]
        peak = max(map(abs,region))
        if not 200 < peak < 32767:
            raise ValueError((name_of(row),peak))
        gain = 32768*(10**(row["level"]/20))/peak
        # Zachowaj kontrast głosu, uderzenia i przyziemienia. Usuń ostatnią
        # próbkę na granicy każdego cięcia przed obróbką całego projektu.
        for i in range(size):
            env = min(1,(i//2)/56,((size-i-1)//2)/896)
            region[i] = round(region[i]*gain*env)
        reel[start:start+size] = region
    write_pcm(folder/"mix.wav",reel)
    dump(folder/"cuts.json",index)
    dump(out/"render.json",dict(csound_seconds=elapsed,clips=len(index),frames=len(reel)//2,sha256=sha(folder/"mix.wav")))
    print("CSD",len(index),"clips",round(len(reel)/SR/2,2),"seconds",round(elapsed,3),"s render")


def master(folder, out):
    from media_pipeline import process_audio
    recipe = dict(inputs=[str(folder/"mix.wav")], normalize_db=-4.5,
                  project=str(folder/"Emberfall-Bestiariusz.aup3"), output=str(folder/"master.wav"))
    job = process_audio(recipe,out,"voices")
    if job["status"]!="PASS" or job["wav"]["frames"] != json.loads((out/"render.json").read_text())["frames"]:
        raise ValueError(job)
    dump(out/"edit.json",job)
    print(job["engine"],job["wav"])


def split(folder, out):
    reel = read_pcm(folder/"master.wav")
    index = json.loads((folder/"cuts.json").read_text())
    target = folder/"delivery"
    target.mkdir(exist_ok=False)
    info = {}
    for row in index:
        start = 2*row["start"]
        x = reel[start:start+2*row["frames"]]
        for j in range(48):
            scale = j/48
            x[2*j] = round(x[2*j]*scale)
            x[2*j+1] = round(x[2*j+1]*scale)
            x[-2*j-1] = round(x[-2*j-1]*scale)
            x[-2*j-2] = round(x[-2*j-2]*scale)
        name = name_of(row)
        f = target/(name+".wav")
        write_pcm(f,x)
        assert read_pcm(f) == x
        pk = max(map(abs,x))
        rms = math.sqrt(sum(v*v for v in x)/len(x))
        db = lambda v: round(20*math.log10(v/32768),3)
        info[name] = dict(frames=len(x)//2, sha256=sha(f),peak_dbfs=db(pk),rms_dbfs=db(rms),inputs=row["inputs"])
        if not 200 < pk < 32767 or not rms or len(x) != 2*row["frames"]:
            raise ValueError(name)
    if len(set(r["sha256"] for r in info.values())) != len(index):
        raise ValueError("Identyczne pliki dźwiękowe")
    dump(out/"delivery.json",info)
    print("WAV",len(info))


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--no-audio",action="store_true",required=True)
    cli.add_argument("step",choices=["render","master","split"])
    cli.add_argument("source",type=Path)
    cli.add_argument("report",type=Path)
    args=cli.parse_args()
    args.report.mkdir(exist_ok=True,parents=True)
    {"render":render,"master":master,"split":split}[args.step](args.source.resolve(),args.report.resolve())
