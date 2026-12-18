"""Conservative floor-level clearance tests against the native authoring boxes.

These checks deliberately overestimate the capsule as an axis-aligned box.
They cover static obstacles only, not UE physics, NavMesh or moving actors.
"""
from collections import deque
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
import create_first_descent_floor as floor
import create_valdris_prologue as surface


def walk(start, limits, volumes, radius=42, height=192, step=10):
    # Dilate by half a grid step to guarantee clearance between sample centres.
    blocked = set()
    for (x,y,z), (width,depth,h) in volumes:
        if z+h/2 <= 0 or z-h/2 >= height:
            continue
        sx, sy = width/2 + radius + step/2, depth/2 + radius + step/2
        for i in range(int((x-sx)//step),int((x+sx)//step)+1):
            for j in range(int((y-sy)//step),int((y+sy)//step)+1):
                if abs(i*step-x) <= sx and abs(j*step-y) <= sy:
                    blocked.add((i*step,j*step))
    if start in blocked:
        raise ValueError(f"Blocked start {start}")
    left, right, bottom, top = limits
    reached = {start}
    pending = deque([start])
    while pending:
        x,y = pending.popleft()
        for candidate in ((x+step,y),(x-step,y),(x,y+step),(x,y-step)):
            u,v = candidate
            if (left <= u <= right and bottom <= v <= top
                    and candidate not in blocked and candidate not in reached):
                reached.add(candidate)
                pending.append(candidate)
    return reached


class Clearance(unittest.TestCase):
    def test_surface(self):
        w,h = surface.FLOOR_SIZE
        margin = 22 + 42 + 5  # half the perimeter wall width, radius, sampling margin
        points = walk(surface.START[:2], (-w/2+margin,w/2-margin,-h/2+margin,h/2-margin),
                      surface.VOLUMES.values())
        for name, anchor in surface.ANCHORS.items():
            self.assertIn(anchor[:2], points, name)
        self.assertIn((-1550,-480), points, "inspection position outside the bench")

    def test_tutorial(self):
        boxes, doors = {}, {}
        def collect(target):
            def box(label, location, size, movable=False):
                self.assertNotIn(label, target)
                self.assertEqual(movable, target is doors)
                target[label] = location, size
            return box
        layout, cells, gate = floor.read_layout()
        floor.build_tutorial_collision(layout, cells, gate, collect(boxes), collect(doors))
        self.assertEqual(list(doors), ["abyss_001_combat_gate"])
        self.assertEqual(len([s for s in boxes if s.startswith("pier_")]), 6)
        center = lambda cell: floor.center(cell,layout["cell_cm"])
        start = center(layout["entry"])
        limits = (-100,3300,-100,1500)
        closed = walk(start,limits,[*boxes.values(),*doors.values()])
        opened = walk(start,limits,boxes.values())
        for key in ("checkpoint","encounter","secret"):
            self.assertIn(center(layout[key]), closed)
        for key in ("anomaly","exit"):
            self.assertNotIn(center(layout[key]), closed)
            self.assertIn(center(layout[key]), opened)
        for cell in (floor.RIVEN_CELL,floor.SECOND_CRAWLER_CELL):
            self.assertIn(center(cell),closed)
        self.assertIn((2000,500),opened)
        self.assertNotIn((2000,500),closed)
        self.assertFalse(any(x<=0 or x>=3200 or y<=0 or y>=1400 for x,y in opened))
        # Negative control. A lowered header must prevent the same traversal.
        boxes["gate_header"] = ((2000,500,240),(25,150,120))
        self.assertNotIn(center(layout["exit"]), walk(start,limits,boxes.values()))
