"""Author Birchwater Vale as a separate, non-localized Skyrim SE plugin."""
import argparse
import collections
import math
import random
import struct
from pathlib import Path

from master_records import editor, first, records


def pack(fmt, *values):
    return struct.pack('<' + fmt, *values)


def field(tag, payload):
    return pack('4sH', tag.encode(), len(payload)) + payload


def text(tag, value):
    return field(tag, value.encode() + b'\0')


def number(tag, key):
    return field(tag, pack('I', key))


class Plugin:
    # All new forms are local to the file after one master.
    def __init__(self):
        self.count = 0
        self.next_id = 0x1000

    def record(self, tag, payload, local=None, flags=0):
        if local is None:
            local = self.next_id
            self.next_id += 1
        self.count += 1
        form = 0x01000000 | local
        return pack('4sIIIIHH', tag.encode(), len(payload), flags, form, 0, 44, 0) + payload

    def group(self, label, kind, payload):
        self.count += 1
        if isinstance(label, str):
            label = label.encode()
        elif isinstance(label, int):
            label = pack('I', 0x01000000 | label)
        return pack('4sI4sIII', b'GRUP', 24 + len(payload), label, kind, 0, 0) + payload

    def header(self):
        body = field('HEDR', pack('fII', 1.7, self.count, self.next_id))
        body += text('SNAM', 'Village Factory | Birchwater Vale')
        body += text('MAST', 'Skyrim.esm') + field('DATA', bytes(8))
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


def make_world(plugin, ids):
    world, persistent = 0x800, 0x801
    body = text('EDID', 'VF_Birchwater') + text('FULL', 'Birchwater Vale')
    body += number('CNAM', ids['SkyrimClimate']) + number('NAM2', ids['RiverWaterFlowNE'])
    body += field('DNAM', pack('ff', 4096, 32)) + field('DATA', b'\x00')
    body += field('NAM0', pack('ff', -16384, -16384)) + field('NAM9', pack('ff', 20480, 20480))
    wrld = plugin.record('WRLD', body, world)
    rng = random.Random(8241)

    def ref(name, x, y, z, yaw=0, local=None):
        data = number('NAME', ids[name]) + field('DATA', pack('6f', x,y,z,0,0,yaw))
        return plugin.record('REFR', data, local, 0x400 if local is not None else 0)

    header = field('DATA', pack('H', 2)) + field('XCLC', pack('iiI', 0,0,0))
    root = plugin.record('CELL', header + field('XCLW', pack('f', -2147483648)), persistent, 0x400)
    anchors = ref('XMarkerHeading', 2048, 2368, 272, 0, 0x802)
    anchors += ref('FarmTable01', 2048, 2560, 256, 0, 0x803)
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
            for _ in range(60):
                x,y = (cx+rng.random())*4096, (cy+rng.random())*4096
                distance = max(abs(x-2048),abs(y-2048))
                if distance < 7760 or abs(x-river(y)) < 520:
                    continue
                z = altitude(x,y)*8
                asset = rng.choice(('TreePineForest01','TreeAspen01','TreePineForest01',
                                    'RockM02','RockM01','TreeFloraMountainFlower01Blue'))
                if z > 2400:
                    continue
                content += ref(asset,x,y,z-6,rng.random()*math.tau)
            if cy == 0 and -2 <= cx <= 2:
                for index in range(16):
                    x = cx*4096 + 128 + index*256
                    if -4940 <= x <= 9050 and abs(x-2048)>230:
                        content += ref('WRIntCHFloorStoneMid01',x,2368,258)
                    if -4940 <= x <= 9050 and index%3==0 and abs(x-2048)>400:
                        content += ref('TreeFloraMountainFlower01Red',x,2610,256)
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
    config=args.parse_args()
    types={b'NPC_',b'PACK',b'OTFT',b'CLAS',b'LTEX',b'STAT',b'TREE',b'WATR',b'CLMT'}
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
    content += residents(plugin,ids,sorted(templates)) + make_world(plugin,ids)
    config.output.parent.mkdir(parents=True,exist_ok=True)
    config.output.write_bytes(plugin.header()+content)
    print('Authored',plugin.count,'records and groups in',config.output.name)


if __name__ == '__main__':
    main()
