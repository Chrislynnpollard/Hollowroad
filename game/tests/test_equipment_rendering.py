"""Compare the development preview with the real firmware equipment renderer."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
from companion_data import WoodlandProject


class EquipmentRenderingTests(unittest.TestCase):
    def test_held_equipment_has_painted_grips(self):
        project = WoodlandProject()
        attachments = json.loads((project.directory / 'equipment_attachments.json').read_text())
        equipment = {name for name, meta in project.manifest.items() if meta.get('kind') == 'equipment'}
        self.assertEqual(set(attachments['grips']), equipment)
        for name, point in attachments['grips'].items():
            with self.subTest(asset=name):
                self.assertGreater(project.images[name].getpixel(tuple(point))[3], 0, name)

    def test_all_loadouts_match_firmware(self):
        project = WoodlandProject()
        tiers = {'sword': ('club','chipped','short','steel','knight','runed'),
                 'shield': ('bark_buckler','wood','iron','steel','tower','runed'),
                 'bow': ('sling','hunting',None,'reinforced','yew','war'),
                 'staff': ('carved_staff','oak','runed','elder','teal','archmage')}
        with tempfile.TemporaryDirectory(prefix='idleatom-equipment-test-') as temporary:
            work = Path(temporary)
            binary = work / 'render'
            subprocess.run(['g++','-std=c++17','-O2',str(ROOT/'tools/render_equipment.cpp'),'-o',str(binary)],check=True)
            subprocess.run([str(binary),str(work)],check=True)
            cases = [line.split('\t')[1] for line in (work/'catalog.tsv').read_text().splitlines()]
            self.assertEqual(len(cases),287)
            reviews={r["name"]:r["options"] for r in json.loads((ROOT/"assets/woodland/armor_review_cases.json").read_text())}
            reviews.update({r["name"]:r["options"] for r in json.loads((ROOT/"assets/woodland/weapon_review_cases.json").read_text())})
            reviews.update({r["name"]:r["options"] for r in json.loads((ROOT/"assets/woodland/early_rare_review_cases.json").read_text())})
            reviews.update({r["name"]:r["options"] for r in json.loads((ROOT/"assets/woodland/woodland_rare_review_cases.json").read_text())})
            self.assertTrue(reviews.keys() <= set(cases))
            progression={r["name"].lower(): r["slot"].lower()+"_item" for r in json.loads((ROOT/"assets/woodland/armor_progression.json").read_text())}
            for name in cases:
                options = {}
                if name in reviews:
                    options.update(reviews[name])
                elif name in progression:
                    options[progression[name]]=name
                elif name=='runekeeper_outfit':
                    options.update(head_item='runestitched_hood',chest_item='runekeeper_vestments',cloth_pants_tier=3,weapon='equip_staff_teal')
                elif name=='trailwarden_outfit':
                    options.update(head_item='ranger_hood',cloth_chest_tier=4,legs_item='trailwarden_leggings',weapon='equip_bow_yew')
                elif name in ('scavenger_vest','runekeeper_vestments'):
                    options['chest_item']=name
                elif name=='trailwarden_leggings':
                    options['legs_item']=name
                elif name in ('ranger_hood','runestitched_hood','iron_kettle_helm'):
                    options['head_item']=name
                elif name=='leather_jacket':
                    options['cloth_chest_tier']=4
                elif name=='leather_cap':
                    options['leather_cap']=True
                elif name=='leather_pants':
                    options['leather_pants']=True
                elif name=='leather_set':
                    options.update(cloth_chest_tier=4,leather_cap=True,leather_pants=True)
                elif name.startswith('quarry_'):
                    options['quarry_helm']=name in ('quarry_helm','quarry_set')
                    options['quarry_greaves']=name in ('quarry_greaves','quarry_set')
                    if name in ('quarry_mail','quarry_set'): options['cloth_chest_tier']=5
                elif name.startswith('cloth_'):
                    _, slot, tier = name.split('_')
                    if slot in ('chest','set'): options['cloth_chest_tier']=int(tier)
                    if slot in ('pants','set'): options['cloth_pants_tier']=int(tier)
                elif name.startswith('chicken_'):
                    options['chicken_hat']=name in ('chicken_hat','chicken_set')
                    options['chicken_pants']=name in ('chicken_pants','chicken_set')
                elif name.startswith('melee_'):
                    tier=int(name[-1])-1
                    options.update(weapon='equip_sword_'+tiers['sword'][tier],shield='equip_shield_'+tiers['shield'][tier],cloth_chest_tier=3,cloth_pants_tier=3)
                elif name.rsplit('_',1)[0] in tiers:
                    category, tier=name.rsplit('_',1)
                    options['shield' if category=='shield' else 'weapon']='equip_'+category+'_'+tiers[category][int(tier)-1]
                elif name=='ivory_goreblade_staged':
                    options['weapon']='equip_rare_ivory_goreblade'
                elif name!='base':
                    options['weapon']='equip_axe_wood' if name=='axe_wood' else 'equip_rare_'+name
                for facing, direction in enumerate(('north','east','south','west')):
                    for pose, state in enumerate(('idle','action')):
                        preview=project.equipment_preview(direction,state,**options)
                        background=Image.new('RGBA',(64,64),(41,40,41,255))
                        background.alpha_composite(preview)
                        with Image.open(work/f'{name}_{facing}_{pose}.ppm') as actual:
                            self.assertEqual(background.convert('RGB').tobytes(),actual.tobytes(),f'{name} {direction} {state}')
            # Exercise the identical C++ renderer with flash equipment stripped
            # and the real pack/cache path enabled (host SD file adapter).
            sdwork=work/'sd';sdwork.mkdir()
            sdbinary=work/'render-sd'
            subprocess.run(['g++','-std=c++17','-O2','-DHOLLOWROAD_TEST_SD_ART',str(ROOT/'tools/render_equipment.cpp'),'-o',str(sdbinary)],check=True)
            subprocess.run([str(sdbinary),str(sdwork)],check=True)
            for expected in work.glob('*.ppm'):
                self.assertEqual(expected.read_bytes(),(sdwork/expected.name).read_bytes(),expected.name+' SD')


if __name__ == '__main__':
    unittest.main()
