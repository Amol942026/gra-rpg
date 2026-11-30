"""Export complete directional art from the registered planar puppets."""
from argparse import ArgumentParser
from pathlib import Path
import hashlib
import json
import time

import numpy as np
from PIL import Image

from marsh_rebuild_paint import complete_paint, keys
from marsh_layered_turn import KeeperTurn, ToadTurn
from marsh_keeper_finish import KeeperFinish
from marsh_keeper_bell import bake as bake_bell
from marsh_keeper_turn_parts import directions


def bake(original, species, layout, detail_source=None):
    base = keys(original, species)
    grid = np.indices(base[0].shape[:2], dtype="f4")
    frames = layout / "frames" / str(species)
    frames.mkdir(parents=True, exist_ok=True)
    rig = ToadTurn(base, grid) if species == 0 else KeeperTurn(base, grid)
    strip = np.clip(np.rint(rig.surface[0].transpose(1, 2, 0)), 0., 255.).astype("u1")
    Image.fromarray(strip).save(layout / f"material-{species}.png")

    if species == 3:
        detail = KeeperFinish(detail_source or original, grid)
        sleeves, feet = directions(detail.sleeves(rig),rig.feet_atlas(detail.front),base)
        sleeves.save(layout / "keeper-sleeves.png")
        feet.save(layout / "keeper-feet.png")
        (layout / "keeper-sockets.bin").write_bytes(rig.sockets(512).tobytes())
        bake_bell(detail.bell()).save(layout / "keeper-bell.png")
        (layout/"rig-poses").mkdir(exist_ok=True)

    for direction in range(512):
        yaw = direction*360/512
        if species==3:
            if direction%4==0:
                pose=rig.frame(yaw)
                pose[...,3]=complete_paint(pose)
                Image.fromarray(pose).save(layout/"rig-poses"/f"{direction:03}.png")
            frame=rig.frame(yaw, feet=False)
        else:
            frame=rig.frame(yaw)
        frame[..., 3] = complete_paint(frame)
        if species == 3:
            frame = detail.dress(rig, yaw, frame)
        Image.fromarray(frame).save(frames / f"{direction:03}.png", compress_level=2)
    receipt = {"angles": 512, "source_sha256": hashlib.sha256(original.read_bytes()).hexdigest()}
    if species == 3:
        receipt["detail_source_sha256"] = hashlib.sha256((detail_source or original).read_bytes()).hexdigest()
    return receipt


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--toad", type=Path)
    parser.add_argument("--keeper", type=Path, required=True)
    parser.add_argument("--keeper-detail", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--keeper-only", action="store_true")
    args = parser.parse_args()
    if not args.keeper_only and args.toad is None:
        parser.error("--toad is required for a combined export")
    start = time.perf_counter()
    sources = [(3, args.keeper)] if args.keeper_only else [(0, args.toad), (3, args.keeper)]
    results = {species: bake(original, species, args.output, args.keeper_detail) for species, original in sources}
    report = {"source": "registered planar art", "species": results,
              "seconds": time.perf_counter() - start}
    (args.output / "flow-receipt.json").write_text(json.dumps(report, indent=2), encoding="utf8")
    print(json.dumps(report))
