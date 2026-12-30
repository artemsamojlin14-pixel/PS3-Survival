#!/usr/bin/env python3
"""Generate original, deterministic PS3 Survival material textures and ambience assets."""
import math, os, random, struct, wave
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1] / "ps3" / "package" / "USRDIR" / "assets"
TEX = ROOT / "textures"
AUDIO = ROOT / "audio"
TEX.mkdir(parents=True, exist_ok=True)
AUDIO.mkdir(parents=True, exist_ok=True)

# 36 distinct 1024x1024 uncompressed TGA materials: forest floor, soil,
# rock, bark, foliage, wood, cloth, hide, water and weathered surfaces.
materials = [
    ("moss", (48, 78, 42)), ("pine_needles", (63, 69, 38)),
    ("wet_soil", (71, 48, 34)), ("dry_soil", (111, 83, 54)),
    ("dark_earth", (52, 39, 31)), ("granite", (105, 108, 104)),
    ("slate", (66, 75, 79)), ("limestone", (145, 137, 115)),
    ("pine_bark", (83, 55, 35)), ("birch_bark", (176, 169, 145)),
    ("oak_bark", (91, 61, 39)), ("spruce_needles", (36, 76, 48)),
    ("fern", (57, 103, 53)), ("grass", (83, 112, 49)),
    ("dead_leaves", (119, 83, 48)), ("pine_wood", (145, 105, 67)),
    ("oak_wood", (129, 87, 52)), ("old_log", (78, 55, 39)),
    ("river_sand", (161, 143, 105)), ("pebbles", (111, 112, 101)),
    ("mud", (76, 59, 43)), ("clay", (139, 86, 62)),
    ("lichen", (112, 128, 74)), ("flower_meadow", (93, 123, 58)),
    ("canvas", (126, 116, 88)), ("rough_cloth", (92, 82, 64)),
    ("tanned_hide", (126, 83, 51)), ("dark_hide", (75, 48, 34)),
    ("weathered_planks", (103, 77, 52)), ("camp_stone", (91, 91, 84)),
    ("charcoal", (42, 42, 39)), ("ash", (121, 119, 109)),
    ("frost_ground", (158, 169, 169)), ("snow", (207, 215, 211)),
    ("shallow_water", (48, 92, 104)), ("deep_water", (25, 55, 72)),
]
W = H = 1024
for idx, (name, base) in enumerate(materials):
    rng = random.Random(0x51A7 + idx * 7919)
    # Low-frequency cell field plus fine grain makes each tile a usable,
    # non-flat material texture rather than a solid-color placeholder.
    cells = [[rng.randrange(-18, 19) for _ in range(64)] for _ in range(64)]
    pix = bytearray()
    for y in range(H):
        cy = y >> 4
        fy = (y & 15) / 16.0
        for x in range(W):
            cx = x >> 4
            fx = (x & 15) / 16.0
            a = cells[cy][cx]
            b = cells[cy][min(63, cx+1)]
            c = cells[min(63, cy+1)][cx]
            d = cells[min(63, cy+1)][min(63, cx+1)]
            n = int((a*(1-fx)*(1-fy)+b*fx*(1-fy)+c*(1-fx)*fy+d*fx*fy))
            grain = rng.randrange(-11, 12)
            wavegrain = int(5*math.sin(x*0.045 + idx)*math.cos(y*0.037))
            # TGA stores BGR, 24-bit, top-left origin.
            for channel in (2, 1, 0):
                v = max(0, min(255, base[channel] + n + grain + wavegrain))
                pix.append(v)
    header = struct.pack("<BBBHHBHHHHBB", 0, 0, 2, 0, 0, 0, 0, 0, W, H, 24, 0x20)
    with (TEX / (name + ".tga")).open("wb") as f:
        f.write(header)
        f.write(pix)

# Original short looping ambience beds, 16-bit mono PCM, no external samples.
def make_ambience(filename, seconds, seed, mode):
    rate = 22050
    rng = random.Random(seed)
    path = AUDIO / filename
    with wave.open(str(path), "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(rate)
        frames = bytearray()
        phase = 0.0
        for i in range(rate * seconds):
            t = i / rate
            noise = rng.uniform(-1, 1)
            phase += 2 * math.pi * (55 + 8 * math.sin(t * 0.13)) / rate
            if mode == "wind":
                s = 0.22*noise + 0.38*math.sin(phase) + 0.12*math.sin(phase*0.47)
            elif mode == "forest":
                chirp = math.sin(2*math.pi*(1300+80*math.sin(t*0.7))*t)
                s = 0.08*noise + (0.13*chirp if int(t*3)%7 == 0 else 0) + 0.05*math.sin(phase*2)
            elif mode == "water":
                s = 0.16*noise + 0.14*math.sin(phase*3.1) + 0.09*math.sin(phase*5.7)
            else:
                s = 0.12*noise + 0.18*math.sin(phase*1.7)
            # Soft loop edges.
            edge = min(1.0, i/(rate*0.35), (rate*seconds-i)/(rate*0.35))
            sample = int(max(-1,min(1,s*edge))*17000)
            frames += struct.pack("<h", sample)
        w.writeframes(frames)

make_ambience("forest_wind.wav", 60, 101, "wind")
make_ambience("forest_birds.wav", 45, 202, "forest")
make_ambience("stream.wav", 45, 303, "water")
make_ambience("night_forest.wav", 60, 404, "night")
make_ambience("interior_wind.wav", 30, 505, "wind")

# Small human-readable manifest documenting original generated assets.
with (ROOT / "ASSET_MANIFEST.txt").open("w") as f:
    f.write("PS3 Survival original procedural assets\n")
    f.write("36 unique 1024x1024 24-bit TGA material textures.\n")
    f.write("5 original PCM ambience loops (forest, birds, stream, night, wind).\n")
    f.write("Generated deterministically by tools/generate_assets.py.\n")
print("Generated", len(materials), "textures and 5 ambience loops")
