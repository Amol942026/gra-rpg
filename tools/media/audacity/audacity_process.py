"""Wsadowa edycja w Audacity. Nie odtwarza i nie zamyka żadnego projektu."""
import argparse
import json
import math
from pathlib import Path
import shutil
import uuid
import wave

from audacity_control import AudacityClient, AudacityError
from audacity_workflow import AudacityProject, file_sha, fresh


def source_duration(inputs):
    durations = []
    for path in inputs:
        try:
            with wave.open(str(path), "rb") as wav:
                durations.append(wav.getnframes()/wav.getframerate())
        except (wave.Error, EOFError):
            return None
    return max(durations, default=None)


def check_length(stats, start, end, exact):
    # GetInfo zaokrągla do sześciu cyfr znaczących. Dla WAV porównaj rzeczywiste ramki.
    expected = round(end*48000)-round(start*48000)
    if exact:
        valid = stats["frames"] == expected
    else:
        valid = abs(stats["seconds"]-(end-start)) <= max(1/48000, 0.00001*end)
    if not valid:
        raise AudacityError(f"Długość eksportu {stats['frames']} ramek, oczekiwano {expected}.")


def process(recipe_path):
    recipe = json.loads(recipe_path.read_text(encoding="utf-8-sig"))
    inputs = [Path(p).resolve(strict=True) for p in recipe.get("inputs", [])]
    source = recipe.get("project_source")
    if not (inputs or source) or recipe.get("channels", 2) != 2 or recipe.get("sample_rate", 48000) != 48000:
        raise ValueError("Potrzebne wejście i format stereo 48 kHz.")
    output = fresh(recipe["output"], ".wav")
    project = fresh(recipe.get("project") or output.with_suffix(".aup3"), ".aup3")
    duration = source_duration(inputs) if not source else None
    hashes = {str(p): file_sha(p) for p in inputs+([Path(source)] if source else [])}
    work = Path(r"C:\AI2D\pipeline\runs")/("audacity-"+uuid.uuid4().hex)
    work.mkdir(parents=True)
    shutil.copyfile(recipe_path, work/"recipe.json")
    effects = []
    for fx in recipe.get("effects", []):
        if fx["command"] != "Echo" or set(fx["params"]) != {"Delay", "Decay"}:
            raise ValueError("Obsługiwany efekt to Echo z parametrami Delay i Decay.")
        delay, decay = float(fx["params"]["Delay"]), float(fx["params"]["Decay"])
        if not (0 < delay <= 60 and 0 <= decay < 1):
            raise ValueError("Nieprawidłowe echo.")
        effects.append(f"Delay={delay} Decay={decay}")
    with AudacityClient(auto_start=True, log_path=work/"commands.jsonl") as client:
        edit = AudacityProject.create(client, work, project.stem, source)
        for path in inputs:
            edit.import_audio(path)
        tracks = edit.tracks()
        for index, gain in recipe.get("track_gain_db", {}).items():
            if not (0 <= int(index) < len(tracks) and -60 <= float(gain) <= 24):
                raise ValueError("Nieprawidłowy indeks lub wzmocnienie ścieżki.")
            edit.command("SelectTracks", f"Track={int(index)} TrackCount=1 Mode=Set")
            edit.command("SetTrackAudio", f"Volume={float(gain)}")
        edit.select_all()
        if recipe.get("mix") and len(tracks)>1:
            edit.command("MixAndRender")
            if len(edit.tracks()) != 1:
                raise AudacityError("Niepoprawne połączenie ścieżek.")
            edit.select_all()
        sel = client.info("Selection")
        if duration is not None:
            sel = {"Start": 0., "End": duration}
        cut = recipe.get("trim")
        if cut:
            start, end = float(cut["start"]), min(sel["End"], float(cut["end"]))
            edit.trim(start, end)
        else:
            start, end = sel["Start"], sel["End"]
        for params in effects:
            edit.command("Echo", params)
        for key, command in (("fade_in", "FadeIn"), ("fade_out", "FadeOut")):
            seconds = float(recipe.get(key, 0))
            if not math.isfinite(seconds) or seconds < 0 or seconds > end-start:
                raise ValueError("Nieprawidłowa długość wyciszenia.")
            if seconds:
                edit.select_all()
                if key == "fade_in":
                    edit.select_time(start, start+seconds)
                else:
                    edit.select_time(end-seconds, end)
                edit.command(command)
        if recipe.get("normalize_db") is not None:
            edit.select_all()
            edit.normalize(float(recipe["normalize_db"]))
        stats = edit.export_wav(output)
        edit.save_project(project)
        retained = edit.release_saved_project()
        check_length(stats, start, end, duration is not None)
    if any(file_sha(k) != h for k, h in hashes.items()):
        raise AudacityError("Źródło zmieniło się podczas obróbki.")
    report = dict(status="PASS", engine="Audacity 3.7.9", output=str(output),
                  project=str(project), wav=stats, source_hashes=hashes, retained_project=retained,
                  work_directory=str(work), audio_played=False)
    (work/"report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--recipe", type=Path, required=True)
    parser.add_argument("--no-audio", action="store_true", help="Zawsze bez odsłuchu.")
    args = parser.parse_args()
    print(json.dumps(process(args.recipe.resolve(strict=True)), indent=2))
