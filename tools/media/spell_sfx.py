"""Montaż czarów z lokalnych nagrań Stable Audio 3 Small SFX bez odsłuchu."""
import argparse
from pathlib import Path

from interaction_sfx import master, render, split

# Czas w ms, docelowe LUFS i poziom wczesnych odbić. Kontakt z wrogiem
# zostawia miejsce w miksie na wybuch oraz głos i upadek stworzenia.
MIX = {
    "fire-rain-cast": (590, -18.5, .12),
    "fire-rain-wave": (515, -20.5, .09),
    "stone-skin-cast": (1160, -18.5, .11),
    "fury-cast": (1050, -18.5, .09),
    "fireball-hit": (330, -20, .04),
    "ice-hit": (395, -20, .07),
    "lightning-hit": (365, -20, .05),
    "fire-rain-hit": (265, -21, .03),
}


def arrange_spell(add, name, variant):
    speed = (1, .934, 1.055)[variant]
    delay = (0, 9, -6)[variant]
    side = (-.13, .12, -.07)[variant]
    if name == "fire-rain-cast":
        # Narastanie do pierwszego uderzenia w 0,50 s.
        add("fire-crackle", 0, 44, 315, .34, .94*speed, side)
        add("rain-summon", 0, 172, 705, .95, .96*speed, 0, 12)
        add("rain-streak", 302+delay, 20, 380, .54, 1.24*speed, -side, 16)
    elif name == "fire-rain-wave":
        # Każda fala kończy się przed następną. Zmienna kolejność uderzeń żaru.
        add("rain-crater", 0, (173, 993, 1252)[variant], 476, .84, .93*speed)
        add("rain-streak", 0, 72, 540, .53, 1.07*speed, side, 5)
        add("rain-crater", 95+delay, (1260, 172, 994)[variant], 362, .47, 1.12*speed, -side)
        add("fire-crackle", 157+delay, 242+variant*93, 355, .29, speed, side)
    elif name == "stone-skin-cast":
        add("stone-rise", 0, 151, 995, .85, .89*speed, 0, 8)
        for i, pitch in enumerate((1.13, .95, .69)):
            add("stone-lock", 32+i*(236+delay), 0, 290, .58+i*.12, pitch*speed, side*(1-i))
        add("stone-rune", 576+delay, 0, 711, .42, .78*speed, 0, 6)
    elif name == "fury-cast":
        add("fury-pulse", 0, 8, 460, .91, 1.05*speed)
        add("fury-breath", 0, 96, 1040, .84, speed, 0, 16)
        add("fury-metal", 86+delay, 193, 768, .42, 1.12*speed, side, 38)
        add("fury-pulse", 450+delay, 944, 500, .81, .88*speed)
    elif name == "fireball-hit":
        add("fire-snap", 0, 449, 389, 1, 1.15*speed, 0, 1)
        add("fire-crackle", 18+delay, (285, 578, 775)[variant], 316, .55, speed, side)
    elif name == "ice-hit":
        add("ice-core", 0, 166, 236, 1, .80*speed, 0, 1)
        add("ice-shards", 13+delay, 0, 426, .68, 1.08*speed, side, 1)
        add("ice-shards", 78+delay, 137+variant*31, 268, .24, .81*speed, -side)
    elif name == "lightning-hit":
        add("lightning-arc", 0, 6, 250, .96, speed, 0, 1)
        add("thunder-clap", 14+delay, 6, 453, .72, 1.14*speed)
        add("lightning-arc", 93+delay, 9, 170, .29, 1.32*speed, side)
    elif name == "fire-rain-hit":
        add("rain-strike", 0, 495, 322, 1, 1.19*speed, 0, 1)
        add("fire-crackle", 16+delay, (585, 335, 139)[variant], 295, .48, 1.26*speed, side)
    else:
        raise KeyError(name)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--no-audio", action="store_true", required=True)
    cli.add_argument("stage", choices=("render", "master", "split"))
    cli.add_argument("source", type=Path)
    cli.add_argument("dest", type=Path)
    cli.add_argument("log", type=Path)
    args = cli.parse_args()
    if args.stage == "render":
        render(args.source.resolve(), args.dest.resolve(), MIX, arrange_spell)
    elif args.stage == "master":
        master(args.dest.resolve(), args.log.resolve(), "Czary")
    else:
        split(args.dest.resolve(), args.log.resolve(), MIX)
