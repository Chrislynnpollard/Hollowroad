"""Check the source-to-runtime contract for frontier art and settlement progression."""
import json
from pathlib import Path
import unittest
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]
PACK=ROOT/'assets/woodland'
class FrontierAssets(unittest.TestCase):
    def test_mossgate_hen(self):
        source=json.loads((PACK/'source/mossgate_hen.json').read_text())
        manifest=json.loads((PACK/'assets.json').read_text())['assets']
        meta=manifest['mossgate_hen']
        self.assertEqual(meta['size'],source['size'])
        self.assertEqual(meta['pivot'],source['pivot'])
        payload=(PACK/'rgb565/mossgate_hen.idx8').read_bytes()
        palette=json.loads((PACK/'palette.json').read_text())['colors']
        with Image.open(PACK/meta['file']) as image:
            self.assertEqual(list(image.size),source['size'])
            self.assertEqual(len(payload),image.width*image.height)
            expected=[tuple(bytes.fromhex(palette[pixel][1:]))+(255 if pixel else 0,) for pixel in payload]
            self.assertEqual(list(image.convert('RGBA').getdata()),expected)
        self.assertGreater(len(set(payload)-{0}),3)
        self.assertNotEqual(payload,(PACK/'rgb565/chicken.idx8').read_bytes())

    def test_town_life_atlas_contract(self):
        recipe=json.loads((PACK/'source/frontier/town_life.json').read_text())
        manifest=json.loads((PACK/'assets.json').read_text())['assets']
        self.assertEqual(len(recipe['assets']),15)
        for name,spec in recipe['assets'].items():
            self.assertEqual(manifest[name]['size'],spec['size'])
            self.assertEqual(manifest[name]['pivot'],spec['pivot'])
            payload=(PACK/'rgb565'/f'{name}.idx8').read_bytes()
            self.assertEqual(len(payload),spec['size'][0]*spec['size'][1])
            self.assertIn(0,payload)
            self.assertGreater(len(set(payload)-{0}),3)
            self.assertLess(max(payload),64)
        self.assertNotEqual((PACK/'rgb565/mossgate_hen.idx8').read_bytes(),
                            (PACK/'rgb565/mossgate_rooster.idx8').read_bytes())

    def test_native_assets(self):
        index=json.loads((PACK/'rgb565/index.json').read_text())
        entries=index['assets'] if isinstance(index,dict) and 'assets' in index else index
        names=entries if isinstance(entries,dict) else {x['name']:x for x in entries}
        for enemy in ('mossback_toad','hedge_scavenger'):
            for direction in ('north','east','south','west'):
                frames=[]
                for pose in ('idle','walk','attack'):
                    name=f'{enemy}_{direction}_{pose}'
                    image=Image.open(PACK/'sprites'/f'{name}.png')
                    self.assertEqual(image.size,(32,32));self.assertIn(name,names)
                    self.assertEqual(len((PACK/'rgb565'/f'{name}.idx8').read_bytes()),1024)
                    frames.append(image.tobytes())
                self.assertGreater(len(set(frames)),1)
    def test_mossgate_destination(self):
        profiles=json.loads((PACK/'maps/frontier_districts.json').read_text())
        town=profiles['mossgate_market'];west,north,east,south=town['destination']['sanctuary']
        for x,y in town['encounter_positions']:
            self.assertFalse(west<=x<=east and north<=y<=south)
        for name,size in [('wayfarer_monument',(64,64)),('town_banner',(40,48)),('inn_sign',(24,40)),('flower_planter',(48,24))]:
            with Image.open(PACK/'sprites'/f'mossgate_{name}.png') as image:self.assertEqual(image.size,size)
        self.assertEqual(len(town['residents']),3)
        patrols=town['resident_patrols']
        self.assertEqual(len(patrols),len(town['residents']))
        for resident,route in zip(town['residents'],patrols):
            self.assertGreaterEqual(len(route),2)
            self.assertEqual(route[0],resident[:2])
            for x,y in route:
                self.assertTrue(west<=x<=east and north<=y<=south)

    def test_old_quarry_anchor(self):
        manifest=json.loads((PACK/'assets.json').read_text())['assets']
        sizes={'mine_entrance':(112,80),'quarry_crane':(96,80),'broken_ore_cart':(64,48),
               'copper_outcrop':(56,48),'cut_stone_stack':(64,48),'foreman_board':(56,56)}
        for name,size in sizes.items():
            asset=f'quarry_{name}'
            self.assertEqual(tuple(manifest[asset]['size']),size)
            self.assertEqual(len((PACK/'rgb565'/f'{asset}.idx8').read_bytes()),size[0]*size[1])
        world=json.loads((PACK/'maps/old_quarry_road.json').read_text())
        active=[prop['asset'] for prop in world['objects'] if not prop.get('disabled')]
        self.assertEqual(active.count('quarry_mine_entrance'),1)
        self.assertEqual(active.count('quarry_copper_outcrop'),4)
        self.assertEqual(active.count('town_resident_1_south'),1)
        self.assertEqual(world['encounter_markers'][7]['enemy'],'great_grizzly')
        self.assertEqual(world['encounter_markers'][7]['level_bonus'],15)

    def test_progression_equipment_icons(self):
        manifest=json.loads((PACK/'assets.json').read_text())['assets']
        names=('steel_sword','reinforced_bow','elder_staff','steel_shield',
               'knight_sword','yew_bow','teal_staff','tower_shield',
               'runed_sword','war_bow','archmage_staff','runed_shield')
        payloads=[]
        for name in names:
            asset='item_'+name
            self.assertEqual(manifest[asset]['size'],[16,16])
            payload=(PACK/'rgb565'/f'{asset}.idx8').read_bytes()
            self.assertEqual(len(payload),256)
            self.assertGreater(len(set(payload)-{0}),3)
            payloads.append(payload)
        self.assertEqual(len(set(payloads)),len(names))

    def test_starter_equipment_art(self):
        manifest=json.loads((PACK/'assets.json').read_text())['assets']
        names=('club','sling','carved_staff','bark_buckler')
        item_payloads=[]
        held_payloads=[]
        held_names=('equip_sword_club','equip_bow_sling',
                    'equip_staff_carved_staff','equip_shield_bark_buckler')
        for name,held in zip(names,held_names):
            item='item_'+name
            self.assertEqual(manifest[item]['size'],[16,16])
            self.assertEqual(manifest[held]['size'],[16,16])
            item_payload=(PACK/'rgb565'/f'{item}.idx8').read_bytes()
            held_payload=(PACK/'rgb565'/f'{held}.idx8').read_bytes()
            self.assertEqual(len(item_payload),256)
            self.assertEqual(len(held_payload),256)
            self.assertGreater(len(set(item_payload)-{0}),3)
            self.assertGreater(len(set(held_payload)-{0}),3)
            item_payloads.append(item_payload)
            held_payloads.append(held_payload)
        self.assertEqual(len(set(item_payloads)),len(names))
        self.assertEqual(len(set(held_payloads)),len(names))

    def test_consumable_item_art(self):
        manifest=json.loads((PACK/'assets.json').read_text())['assets']
        names=('trail_bread','hearty_stew','greater_health_potion','focus_tonic')
        payloads=[]
        for name in names:
            asset='item_'+name
            self.assertEqual(manifest[asset]['size'],[16,16])
            payload=(PACK/'rgb565'/f'{asset}.idx8').read_bytes()
            self.assertEqual(len(payload),256)
            self.assertGreater(len(set(payload)-{0}),3)
            payloads.append(payload)
        self.assertEqual(len(set(payloads)),len(names))

    def test_transition_and_loot(self):
        profiles=json.loads((PACK/'maps/tier3_ring.json').read_text())
        self.assertEqual(len(profiles),24)
        self.assertEqual({tuple(p['chunk']) for p in profiles.values()},
                         {(x,y) for x in range(-3,4) for y in range(-3,4) if max(abs(x),abs(y))==3})
        for name,p in profiles.items():
            world=json.loads((PACK/'maps'/f'{name}.json').read_text())
            self.assertEqual(world['chunk'],p['chunk'])
            self.assertEqual(world['terrain_set'],'tier3_'+p['stage'])
            self.assertLessEqual(len(world['objects']),320)
            if not p.get('detailed'):
                self.assertEqual(world['zone_name'],name)
                self.assertGreaterEqual(sum(o['asset'].startswith(('frontier_','quarry_'))
                                            for o in world['objects'] if not o.get('disabled')),10)
        loot=json.loads((PACK/'source/frontier/loot_catalog.json').read_text())
        self.assertEqual(len(loot),12)
if __name__=='__main__':unittest.main()
