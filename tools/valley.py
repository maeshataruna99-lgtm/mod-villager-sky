"""Author Birchwater Vale as a separate, non-localized Skyrim SE plugin."""
import argparse
import collections
import math
import random
import struct
from pathlib import Path

from master_records import editor, first, records
from valley_nav import LOCAL, add_navigation


def pack(fmt, *values):
    return struct.pack('<' + fmt, *values)


def field(tag, payload):
    return pack('4sH', tag.encode(), len(payload)) + payload


def text(tag, value):
    return field(tag, value.encode() + b'\0')


def number(tag, key):
    return field(tag, pack('I', key))


class Plugin:
    # The file's records follow Skyrim.esm and HearthFires.esm in the master table.
    def __init__(self):
        self.count = 0
        self.next_id = 0x1000

    def record(self, tag, payload, local=None, flags=0):
        if local is None:
            local = self.next_id
            self.next_id += 1
        self.count += 1
        form = LOCAL | local
        return pack('4sIIIIHH', tag.encode(), len(payload), flags, form, 0, 44, 0) + payload

    def group(self, label, kind, payload):
        self.count += 1
        if isinstance(label, str):
            label = label.encode()
        elif isinstance(label, int):
            label = pack('I', LOCAL | label)
        return pack('4sI4sIII', b'GRUP', 24 + len(payload), label, kind, 0, 0) + payload

    def header(self):
        body = field('HEDR', pack('fII', 1.7, self.count, self.next_id))
        body += text('SNAM', 'Village Factory | Birchwater Vale')
        body += text('MAST', 'Skyrim.esm') + field('DATA', bytes(8))
        body += text('MAST', 'HearthFires.esm') + field('DATA', bytes(8))
        return pack('4sIIIIHH', b'TES4', len(body), 0, 0, 0, 44, 0) + body


def river(y):
    return -7260 + 380 * math.sin(y / 1470) + 160 * math.cos(y / 620)


def altitude(x, y):
    # Height units are eight game units. Every 33x33 patch shares its edges.
    d = abs(x - river(y))
    if d < 730:
        return round(32 - min(1, (730 - d) / 440) * 52)
    dx, dy = x - 2048, y - 2048
    radius = max(abs(dx), abs(dy))
    if radius <= 7680:
        return 32
    relief = 0.64 + 0.19 * math.cos(y / 950) + 0.15 * math.sin(x / 830)
    rise = min(800, ((radius - 7680) / 340) ** 2)
    return round(32 + min(1, (d - 730) / 1500) * rise * relief)


def land(cx, cy, ids):
    normals = bytearray()
    deltas = bytearray()
    colors = bytearray()
    base = altitude(cx * 4096, cy * 4096)
    for j in range(33):
        y = cy * 4096 + j * 128
        for i in range(33):
            x = cx * 4096 + i * 128
            z = altitude(x, y)
            previous = altitude(x-128, y) if i else altitude(x, y-128) if j else base
            deltas.extend(pack('b', z - previous))
            normal = (altitude(x-128, y)-altitude(x+128, y),
                      altitude(x, y-128)-altitude(x, y+128), 32)
            scale = 127 / math.hypot(*normal)
            normals.extend(pack('3b', *(round(v * scale) for v in normal)))
            shade = round(234 + 9 * math.sin(x/455) * math.cos(y/576))
            colors.extend((shade, shade, shade-5))
    body = number('DATA', 0x0F) + field('VNML', normals)
    body += field('VHGT', pack('f', base) + deltas + bytes(3)) + field('VCLR', colors)
    for q in range(4):
        x = 4096*cx + 1024 + 2048*(q%2)
        y = 4096*cy + 1024 + 2048*(q//2)
        surface = 'LFieldGrass01NoGrass'
        if abs(x-river(y)) < 1030:
            surface = 'LRiverMud01NoGrass'
        elif max(abs(x-2048), abs(y-2048)) > 7680:
            surface = 'LPineForest02' if altitude(x,y) < 210 else 'LReachGrass01'
        elif (cx+cy+q)%3 == 0:
            surface = 'LFieldGrass02NoGrass'
        body += field('BTXT', pack('IBBh', ids[surface], q, 0, -1))
    return body


def coords(x, y):
    return pack('hh', y, x)


def map_marker(plugin, edid, title, x, y, z, local, marker_type=3):
    # STAT 0x00000010 = MapMarker; FNAM 0x03 = Visible (0x01) + Can Travel To (0x02).
    data = text('EDID', edid) + number('NAME', 0x10)
    data += field('XMRK', b'') + field('FNAM', pack('B', 0x03))
    data += text('FULL', title) + field('TNAM', pack('H', marker_type))
    data += field('DATA', pack('6f', x, y, z, 0, 0, 0))
    return plugin.record('REFR', data, local, 0x400)


def make_world(plugin, ids):
    world, persistent = 0x800, 0x801
    body = text('EDID', 'VF_Birchwater') + text('FULL', 'Birchwater Vale')
    body += number('WNAM', 0x3C) + field('PNAM', pack('H', 0x0004))
    body += number('CNAM', ids['SkyrimClimate']) + number('NAM2', ids['RiverWaterFlowNE'])
    body += field('DNAM', pack('ff', 4096, 32)) + field('ONAM', pack('4f', 1.0, 0.0, 0.0, 0.0))
    body += field('DATA', b'\x00')
    body += field('NAM0', pack('ff', -16384, -16384)) + field('NAM9', pack('ff', 20480, 20480))
    wrld = plugin.record('WRLD', body, world)
    rng = random.Random(8241)

    def ref(name, x, y, z, yaw=0, local=None):
        data = number('NAME', ids[name]) + field('DATA', pack('6f', x,y,z,0,0,yaw))
        return plugin.record('REFR', data, local, 0x400 if local is not None else 0)

    def actor_ref(name, x, y, z, yaw=0):
        data = number('NAME', ids[name]) + field('DATA', pack('6f', x,y,z,0,0,yaw))
        return plugin.record('ACHR', data)

    # Three stone bridges aligned with South (y=5), Main (y=12), and North (y=19) grid roads.
    bridge_ys = (-2112.0, 2368.0, 6848.0)
    road_ys = (-2112.0, 2368.0, 6848.0)
    west_avenue_x = -4672.0

    # Peaceful wildlife placed in outer meadows/forests away from buildable plateau & river.
    wildlife_spots = (
        ('EncDeer',      -9600.0,  -4200.0, 0.8),
        ('EncDeer',      -9250.0,  -3850.0, 1.4),
        ('EncElk',       -9900.0,   4400.0, 2.2),
        ('EncElkFemale', -9550.0,   4750.0, 2.6),
        ('EncDeer',      11400.0,  -2800.0, 3.8),
        ('EncDeer',      11750.0,  -2450.0, 4.1),
        ('EncElk',       11500.0,   5200.0, 5.1),
        ('EncElkFemale', 11850.0,   5550.0, 5.5),
        ('EncFox',       -9400.0,    900.0, 0.4),
        ('EncFox',       11200.0,   1400.0, 3.1),
        ('EncFox',        2400.0,  11200.0, 4.7),
        ('EncHare',       1600.0,  -7200.0, 1.2),
        ('EncHare',       3400.0,  -7400.0, 2.5),
        ('EncHare',       4600.0,  11000.0, 0.9),
    )

    trees = (
        'TreePineForest01', 'TreePineForest02', 'TreePineForest03',
        'TreePineForest04', 'TreePineForest05',
        'TreeAspen01', 'TreeAspen02', 'TreeAspen03', 'TreeAspen05', 'TreeAspen06',
    )
    understory = (
        'TreeFallForestShrub01', 'TreeFallForestShrub02',
        'TreePineShrub01', 'TreePineShrub02', 'TreePineShrub03',
        'TreeFallForestFernCluster01', 'TreeFallForestFernCluster02',
        'TreeFallForestFernCluster03', 'TreeFallForestFernCluster04',
    )
    wildflowers = (
        'TreeFloraMountainFlower01Blue', 'TreeFloraMountainFlower01Red',
        'TreeFloraMountainFlower01Purple', 'TreeFloraMountainFlower02Blue',
        'TreeFloraMountainFlower02Red', 'TreeFloraLavender01',
        'TreeFloraThistle01', 'TreeFloraTundraCotton01', 'TreeFloraJuniper01',
    )
    mushrooms = ('FloraMushroom01', 'FloraMushroom02', 'FloraMushroom03')
    river_props = ('RockM01', 'RockM02', 'CoastDriftWood01', 'CoastDriftWood02')

    header = field('DATA', pack('H', 2)) + field('XCLC', pack('iiI', 0,0,0))
    root = plugin.record('CELL', header + field('XCLW', pack('f', -2147483648)), persistent, 0x400)
    px, py = 2048.0, 2368.0
    anchors = ref('XMarkerHeading', px, py - 80.0, 272, 0, 0x802)
    anchors += map_marker(plugin, 'VF_ValeMapMarker', 'Birchwater Vale', px, py, 272.0, 0x804, 3)
    # Clean central hub: only Universal Storage (left) and Notice Board (right) on flat ground, 200 units apart.
    notice_data = text('EDID', 'VF_PlazaNoticeBoard') + number('NAME', LOCAL | 0x812)
    notice_data += field('DATA', pack('6f', px + 100.0, py + 232.0, 256.0, 0.0, 0.0, math.pi))
    anchors += plugin.record('REFR', notice_data, 0x806, 0x400)
    storage_data = text('EDID', 'VF_UniversalStorageRef') + number('NAME', LOCAL | 0x813)
    storage_data += field('DATA', pack('6f', px - 100.0, py + 232.0, 256.0, 0.0, 0.0, math.pi))
    anchors += plugin.record('REFR', storage_data, 0x807, 0x400)
    # One fixed placement origin per buildable cell, kept separate from player travel.
    for cy in range(-2,3):
        for cx in range(-2,3):
            anchors += ref('XMarkerHeading', cx*4096+2048, cy*4096+2048, 272,
                           0, 0x820+(cy+2)*5+cx+2)
    root += plugin.group(persistent, 6, plugin.group(persistent, 8, anchors))
    blocks = collections.defaultdict(lambda: collections.defaultdict(list))
    for cy in range(-4,5):
        for cx in range(-4,5):
            local = 0x900 + (cy+4)*9 + cx+4
            cell = text('EDID', f'VF_Vale{cx+4}{cy+4}')
            cell += field('DATA', pack('H',2)) + field('XCLC',pack('iiI',cx,cy,0))
            cell += field('XCLW',pack('f',32))
            content = plugin.record('LAND',land(cx,cy,ids))
            x0, x1 = cx * 4096.0, (cx + 1) * 4096.0
            y0, y1 = cy * 4096.0, (cy + 1) * 4096.0

            # Stone bridges crossing the river aligned with the three main east-west roads.
            for by in bridge_ys:
                bx = river(by)
                if x0 <= bx < x1 and y0 <= by < y1:
                    content += ref('BridgeShort01', bx, by, 256.0, math.pi / 2.0)
                    content += ref('RTLampPost01', bx + 840.0, by + 270.0, 256.0, math.pi)
                    content += ref('RTLampPost01', bx - 840.0, by - 270.0, 256.0, 0.0)

            # Rich surrounding forest, understory shrubs/ferns, wildflowers, and mushrooms.
            for _ in range(95):
                x, y = (cx + rng.random()) * 4096.0, (cy + rng.random()) * 4096.0
                distance = max(abs(x - 2048.0), abs(y - 2048.0))
                river_dist = abs(x - river(y))
                near_bridge = any(abs(y - by) < 520.0 and river_dist < 1750.0 for by in bridge_ys)
                if distance < 7760.0 or river_dist < 560.0 or near_bridge:
                    continue
                z = altitude(x, y) * 8.0
                if z > 2400.0:
                    continue
                roll = rng.random()
                if river_dist < 980.0 and roll < 0.45:
                    asset = rng.choice(river_props if roll < 0.25 else wildflowers)
                elif roll < 0.42:
                    asset = rng.choice(trees)
                elif roll < 0.68:
                    asset = rng.choice(understory)
                elif roll < 0.90:
                    asset = rng.choice(wildflowers)
                elif roll < 0.96:
                    asset = rng.choice(('RockM01', 'RockM02'))
                else:
                    asset = rng.choice(mushrooms)
                content += ref(asset, x, y, z - 6.0, rng.random() * math.tau)

            # Peaceful wildlife actors in outer meadows/forests.
            for species, wx, wy, wyaw in wildlife_spots:
                if x0 <= wx < x1 and y0 <= wy < y1:
                    wz = altitude(wx, wy) * 8.0 + 4.0
                    content += actor_ref(species, wx, wy, wz, wyaw)

            # Paved horizontal main roads (y=5, 12, 19) + flat east bridge approaches + roadside lanterns & flowers.
            for ry in road_ys:
                if not (y0 <= ry < y1):
                    continue
                rx_bridge = river(ry)
                for index in range(16):
                    x = cx * 4096.0 + 128.0 + index * 256.0
                    on_grid_road = -4940.0 <= x <= 9050.0
                    on_east_approach = (rx_bridge + 740.0) <= x < -4940.0
                    # Never place flat 256x256 slabs on sloped terrain (prevents floating step artifacts).
                    is_flat = abs(altitude(x - 128.0, ry) - altitude(x + 128.0, ry)) <= 1 and altitude(x, ry) == 32
                    if (on_grid_road or on_east_approach) and is_flat:
                        content += ref('WRIntCHFloorStoneMid01', x, ry, 258.0)
                        if on_grid_road and index % 3 == 0 and abs(x - 2048.0) > 360.0:
                            flower = 'TreeFloraMountainFlower01Red' if ry == 2368.0 else 'TreeFloraLavender01'
                            content += ref(flower, x, ry + 242.0, 256.0, rng.random() * math.tau)
                        if on_grid_road and index in (3, 11) and abs(x - 2048.0) > 420.0:
                            content += ref('RTLampPost01', x, ry - 245.0, 256.0, 0.0)

            # Paved west avenue (x=1 -> X=-4672) linking South, Main, and North roads & bridges.
            if x0 <= west_avenue_x < x1:
                for index in range(16):
                    y = cy * 4096.0 + 128.0 + index * 256.0
                    if -2112.0 <= y <= 6848.0 and all(abs(y - ry) > 140.0 for ry in road_ys):
                        content += ref('WRIntCHFloorStoneMid01', west_avenue_x, y, 258.0)
                        if index % 4 == 0:
                            content += ref('TreeFloraMountainFlower01Blue', west_avenue_x - 240.0, y, 256.0)

            record = plugin.record('CELL',cell,local)
            record += plugin.group(local,6,plugin.group(local,9,content))
            blocks[(cx//32,cy//32)][(cx//8,cy//8)].append(record)
    for block, subblocks in sorted(blocks.items()):
        payload = b''.join(plugin.group(coords(*s),5,b''.join(cells))
                           for s,cells in sorted(subblocks.items()))
        root += plugin.group(coords(*block),4,payload)
    return plugin.group('WRLD',0,wrld + plugin.group(world,1,root))


def residents(plugin, ids, templates):
    result = b''
    for i, (name, base, race, female) in enumerate(templates):
        # Inherit only the complete appearance. No inherited hunter faction, AI or inventory.
        payload = text('EDID', f'VF_Resident{i:02}') + field('OBND',pack('6h',-22,-14,0,22,14,128))
        payload += field('ACBS',pack('IhhHhhHHHhH',0x110|female,0,0,5,1,25,100,35,1,0,0))
        payload += number('TPLT',base) + number('RNAM',race)
        payload += field('AIDT',bytes([0,1,35,3,0,0])+bytes(14))
        payload += number('PKID',ids['DefaultSandboxEditorLocation512'])
        payload += number('CNAM',ids['Farmer']) + text('FULL','Settler') + field('DATA',b'')
        payload += field('DNAM',bytes([15]*18)+bytes(18)+pack('HHH',100,50,100)+bytes(10))
        payload += field('NAM6',pack('f',1)) + field('NAM7',pack('f',50))
        payload += number('DOFT',ids['FarmClothesOutfit01'])
        result += plugin.record('NPC_',payload,0x850+i)
    return plugin.group('NPC_',0,result)


def main():
    args=argparse.ArgumentParser()
    args.add_argument('master',type=Path)
    args.add_argument('output',type=Path)
    args.add_argument('--from-valley', action='store_true',
                      help='Rebuild navigation from an existing VillageFactory ESP')
    config=args.parse_args()
    if config.from_valley:
        result = add_navigation(config.master.read_bytes(), Plugin(), field)
        temp = config.output.with_suffix('.esp.tmp')
        temp.write_bytes(result)
        temp.replace(config.output)
        return
    types={b'NPC_',b'PACK',b'OTFT',b'CLAS',b'LTEX',b'STAT',b'FURN',b'MSTT',b'TREE',b'FLOR',b'WATR',b'CLMT'}
    ids, templates = {}, []
    for kind,key,flags,fields,_ in records(config.master,types,types):
        name = editor(fields)
        ids[name] = key
        if kind == b'NPC_' and name in {f'EncHunter{race}{sex}' for race in ('Nord','Redguard','WoodElf','Imperial') for sex in 'MF'}:
            bits, = struct.unpack_from('<I', first(fields,b'ACBS'))
            if bits & 32 or b'VMAD' in fields:
                raise ValueError('Unsupported template '+name)
            race, = struct.unpack('<I',first(fields,b'RNAM'))
            templates.append((name,key,race,bits&1))
    if len(templates)!=8:
        raise ValueError('Missing appearance records')
    plugin = Plugin()
    sentinel = text('EDID', 'VF_SettlementExists') + field('FNAM', b'f') + field('FLTV', pack('f',0))
    content = plugin.group('GLOB',0,plugin.record('GLOB',sentinel,0x810))
    wheat = text('EDID','VF_FieldWheat') + field('OBND',pack('6h',-76,-69,-28,66,71,112))
    wheat += text('MODL',r'Plants\FloraWheat01.nif')
    content += plugin.group('STAT',0,plugin.record('STAT',wheat,0x811))
    board = text('EDID', 'VF_NoticeBoardActi') + field('OBND', pack('6h', -41, -22, 0, 41, 21, 114))
    board += text('FULL', 'Birchwater Notice Board') + text('MODL', r'Furniture\Noble\NobleLectern01.nif')
    storage = text('EDID', 'VF_UniversalStorageActi') + field('OBND', pack('6h', -55, -35, 0, 55, 35, 55))
    storage += text('FULL', 'Universal Storage') + text('MODL', r'Clutter\Containers\Chest01\Chest01.nif')
    content += plugin.group('ACTI', 0, plugin.record('ACTI', board, 0x812) + plugin.record('ACTI', storage, 0x813))
    content += residents(plugin,ids,sorted(templates)) + make_world(plugin,ids)
    config.output.parent.mkdir(parents=True,exist_ok=True)
    config.output.write_bytes(add_navigation(plugin.header()+content, Plugin(), field))
    print('Authored',plugin.count,'records and groups in',config.output.name)


if __name__ == '__main__':
    main()
