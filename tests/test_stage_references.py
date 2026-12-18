"""Static reference shot and volume regression. Does not prove in-engine visibility."""
from pathlib import Path
import math
import re
import sys
import unittest
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"scripts"))
import create_valdris_prologue as surface


def segment_hits(start, end, volume):
    point,size = volume
    low,high = 0.,1.
    for a,b,c,d in zip(start,end,point,size):
        if a==b:
            if abs(a-c)>d/2:
                return False
        else:
            u,v = sorted(((c-d/2-a)/(b-a),(c+d/2-a)/(b-a)))
            low,high = max(low,u),min(high,v)
    return low<=high


class References(unittest.TestCase):
    def test_camera_sightlines(self):
        src=(ROOT/"Source/Eidolon/UI/EidolonVeyrReferences.h").read_text()
        shots=[tuple(map(int,m.split(","))) for m in re.findall(r"\{([-0-9, ]+)\}",src)]
        self.assertEqual(len(shots),3)
        for x,y,z,a,b,c,fov in shots:
            self.assertTrue(32<=fov<=70)
            self.assertGreater(math.dist((x,y,z),(a,b,c)),100)
            for label,box in surface.VOLUMES.items():
                self.assertFalse(segment_hits((x,y,z),(a,b,c),box),label)
        self.assertTrue(segment_hits((0,0,120),(0,800,120),surface.VOLUMES["guild"]))

    def test_anchors_and_lights(self):
        self.assertEqual(surface.LIGHTS.keys(),surface.ANCHORS.keys())
        for name, (pos,temp,brightness,radius) in surface.LIGHTS.items():
            self.assertTrue(2400<=temp<=7500 and brightness>0)
            self.assertLess(math.dist(pos,surface.ANCHORS[name]),radius)
            for box in surface.VOLUMES.values():
                self.assertFalse(segment_hits(pos,surface.ANCHORS[name],box))

    def test_trial_proxy_occlusion(self):
        # Straight-ahead camera at zero pitch, original 65 x 65 x 160 cm proxy.
        proxy=((0,0,96),(65,65,160))
        cases=[(d,side,segment_hits((-350,side,156),(d-35,0,25),proxy))
               for d in (140,190) for side in (0,60,100)]
        self.assertTrue(all(hit for _,_,hit in cases))
        self.assertFalse(segment_hits((-350,225,156),(155,0,25),proxy))
