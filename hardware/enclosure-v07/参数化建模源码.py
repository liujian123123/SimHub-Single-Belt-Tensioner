"""Two-print electronics enclosure fit study for the Bambu A1 mini.

Source dimensions: LRS-150-24 159x97x30 mm, generic DM556 approx
118x75.5x34 mm, Nano breadboard assembly estimated from user's photo.
The output is a geometric dry-fit prototype, not an electrical certification.
"""
from __future__ import annotations

import json
import math
from pathlib import Path

import numpy as np
import trimesh

OUT = Path(__file__).resolve().parent


def box(lo, hi):
    a, b = np.array(lo, float), np.array(hi, float)
    m = trimesh.creation.box(b - a)
    m.apply_translation((a + b) / 2)
    return m


def cyl(axis, radius, length, start, c1, c2, sections=48):
    m = trimesh.creation.cylinder(radius, length, sections=sections)
    if axis == "x":
        m.apply_transform(trimesh.transformations.rotation_matrix(math.pi/2, [0, 1, 0]))
        m.apply_translation([start+length/2, c1, c2])
    elif axis == "y":
        m.apply_transform(trimesh.transformations.rotation_matrix(math.pi/2, [1, 0, 0]))
        m.apply_translation([c1, start+length/2, c2])
    else:
        m.apply_translation([c1, c2, start+length/2])
    return m


def union(parts):
    return trimesh.boolean.union(parts, engine="manifold")


def subtract(m, cuts):
    return trimesh.boolean.difference([m] + cuts, engine="manifold")


def side_slot(x_start, y0, y1, z, radius=3):
    """Rounded horizontal through-slot in a 4 mm side wall."""
    return union([
        box([x_start, y0, z-radius], [x_start+5, y1, z+radius]),
        cyl("x", radius, 5, x_start, y0, z),
        cyl("x", radius, 5, x_start, y1, z),
    ])


# Coordinates: x left/right, y front/back, z up.  External footprint 174x170.
# Keeping the power supply flat places its terminal screws below an opening
# lid; the DM556 is vertical against the back wall and Nano is tied to the
# underside of the lid above the power supply.
base = subtract(box([0, 0, 0], [174, 170, 114]),
                [box([4, 4, 4], [170, 166, 115])])

# Recessed mains-cord entry. A gland whose external cap protrudes <=24 mm
# from the mounting plate remains inside the 174 mm hard outer envelope.
# The recess is behind the PSU terminal area, leaving x<36 for AC routing.
base = subtract(base, [box([-1, 89, 59], [5, 121, 91])])
base = union([base,
    box([24, 85, 55], [28, 125, 95]),
    box([0, 85, 55], [28, 89, 95]),
    box([0, 121, 55], [28, 125, 95]),
    box([0, 85, 55], [28, 125, 59]),
    box([0, 85, 91], [28, 125, 95]),
])

# Four 5 mm PSU standoffs: nominal PSU envelope x8..167, y16..113, z9..39.
base = union([base] + [box([x-7, y-7, 4], [x+7, y+7, 9])
                       for x in (24, 151) for y in (32, 98)])

# PSU 159x30 side mounting face.  Three M3 holes match the Mean Well drawing:
# along the long edge x+22, x+139; 15 / 6 / 24 from the narrow-edge datum.
# Side face is at y113, fixing wall y117..121, 4 mm away for air flow.
base = union([base, box([4, 117, 4], [170, 121, 45])])

lid_holes = [(8, 8), (166, 8), (8, 162), (166, 162)]
base = union([base] + [cyl("z", 6.2, 110, 4, x, y) for x, y in lid_holes])

cuts = [cyl("y", 1.7, 8, 115, x, z)
        for x, z in ((30, 24), (147, 15), (147, 33))]
cuts += [cyl("z", 2.05, 14, 101, x, y) for x, y in lid_holes]

# Driver face x15..133, y132..166, z20..95.5. Long slots cover variants
# of generic DM556 mounting holes without guessing a fixed 4-hole pattern.
for x in (18, 130):
    for z in (34, 62):
        cuts.append(box([x-2.1, 165, z], [x+2.1, 171, z+18]))

# 20.4 mm is the mounting hole only; the gland must be selected to grip the
# existing cord jacket and fit within the 24 mm recessed depth.
cuts.append(cyl("x", 10.2, 8, 22, 105, 75))

# Control wires exit through the right side.  The USB opening is a cable
# opening, rather than an exact Nano port alignment (breadboard is photo-fit).
cuts += [
    box([169, 72, 68], [175, 100, 84]),
    cyl("x", 5.5, 8, 168, 118, 77),
    cyl("x", 7, 8, 168, 148, 67),
]

# Side-wall open slots. The right side carries the substantial intake/exhaust
# area. The left side is opened only behind the PSU: its front/middle region
# carries the mains cord and is kept unperforated around live terminals.
for z in (30, 46, 62, 78, 95):
    cuts.append(side_slot(170, 25, 60, z))
for z in (30, 46, 95):
    cuts.append(side_slot(170, 107, 132, z))
for z in (30, 46, 94):
    cuts.append(side_slot(170, 140, 150, z))
for z in (28, 44, 88):
    cuts.append(side_slot(-1, 135, 147, z))

# Lower inlet vents remain below the PSU and away from mains terminations.
for x in (43, 75, 107, 139):
    cuts.append(box([x-9, -1, 13], [x+9, 5, 17]))
for y in (33, 56, 79, 102):
    cuts.append(box([170, y-8, 14], [175, y+8, 18]))
base = subtract(base, cuts)

# A flat lid with integrated breadboard plate. When printed top-face-down,
# the plate grows up from the bed with no separate stand or support frame.
lid = union([
    box([0, 0, 114], [174, 170, 118]),
    box([36, 20, 55], [40, 115, 114]), # integrated mains-wire guide wall
    box([40, 100, 47], [135, 104, 114]),
    box([40, 100, 92], [48, 116, 114]),
    box([127, 100, 92], [135, 116, 114]),
])
lid_cuts = []
for x, y in lid_holes:
    lid_cuts += [cyl("z", 1.8, 6, 113, x, y),
                 cyl("z", 3.2, 2, 116.5, x, y)]
for x in (52, 123):
    for z in (62, 92):
        lid_cuts.append(box([x-2.2, 98, z-4], [x+2.2, 106, z+4]))
for y in (26, 36, 46, 56, 144, 154):
    lid_cuts.append(box([55 if y < 100 else 31, y-2, 113],
                        [153 if y < 100 else 143, y+2, 119]))
lid = subtract(lid, lid_cuts)

# Nominal occupied volumes for collision tests and preview. The breadboard
# prism includes the space taken by a Nano and jumper leads, not solid plastic.
psu = box([8, 16, 9], [167, 113, 39])
driver = box([15, 132, 20], [133, 166, 95.5])
breadboard = box([45, 50, 50], [130, 100, 105])
occupancy = {"PSU": psu, "DM556": driver, "Nano+breadboard": breadboard}

collision_mm3 = {}
for name, occupied in occupancy.items():
    for shell_name, shell in (("base", base), ("lid", lid)):
        overlap = trimesh.boolean.intersection([occupied, shell], engine="manifold")
        volume = round(float(overlap.volume), 4) if overlap is not None else 0.0
        collision_mm3[f"{name}/{shell_name}"] = volume
        assert volume < .001, (name, shell_name, volume)

items = [("01_一体底座.stl", base), ("02_一体上盖_含面包板支架.stl", lid)]
checks = []
for filename, model in items:
    printable = model.copy()
    if filename.startswith("02_"):
        printable.apply_transform(trimesh.transformations.rotation_matrix(math.pi, [1, 0, 0]))
    printable.apply_translation(-printable.bounds[0])
    printable.export(OUT / filename)
    readback = trimesh.load_mesh(OUT / filename)
    check = {
        "file": filename,
        "print_extents_mm": [round(float(v), 2) for v in readback.extents],
        "watertight": bool(readback.is_watertight),
        "components": len(readback.split()),
        "volume_mm3": round(float(readback.volume), 1),
    }
    assert readback.is_watertight and readback.is_winding_consistent and check["components"] == 1, check
    assert max(readback.extents) < 180.0, check
    checks.append(check)

scene = trimesh.Scene()
for name, model in [("one-piece-base", base), ("LRS-150-24-occupied", psu),
                    ("DM556-occupied", driver), ("Nano-breadboard-occupied", breadboard)]:
    scene.add_geometry(model, node_name=name)
lid_view = lid.copy(); lid_view.apply_translation([0, 0, 23])
scene.add_geometry(lid_view, node_name="integrated-lid-exploded")
scene.export(OUT / "两件式分解装配.glb")

metadata = {
    "version": "v07 two printed pieces, side-wall vents, all three electronics inside 180x180 footprint",
    "outer_assembled_mm_excluding_gland_and_cables": [174, 170, 118],
    "source_dimensions_mm": {"LRS-150-24": [159, 97, 30],
                             "generic_DM556_nominal": [118, 75.5, 34],
                             "Nano_breadboard_estimated_occupied": [85, 50, 55]},
    "layout": {"PSU": "flat on 5 mm pads, terminal screws accessible from top",
               "DM556": "vertical against rear wall",
               "Nano_breadboard": "vertical, tied to inside of removable lid above PSU",
               "AC_entry": "M20 gland hole in 24 mm recessed side pocket; external gland cap must fit"},
    "print_count": 2,
    "side_vents": "right side multiple rounded slots; left side only rear slots, mains area solid",
    "model_checks": checks,
    "occupied_volume_intersection_mm3": collision_mm3,
    "physical_checks_before_mains": ["PSU side M3 hole positions and screw depth",
                                     "generic DM556 actual holes and connector clearance",
                                     "breadboard plus jumper clearance and cable slack",
                                     "AC cord gland grip, <=24 mm cap protrusion and routing to L/N/FG",
                                     "earth bond, insulation, air clearance and heat rise"],
}
(OUT / "尺寸与检查.json").write_text(json.dumps(metadata, ensure_ascii=False, indent=2))
print(json.dumps(metadata, ensure_ascii=False, indent=2))
