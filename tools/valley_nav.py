"""Author fixed exterior walking corridors and route markers for Birchwater Vale."""
from collections import defaultdict
from struct import pack, unpack_from

GRID = 24
SIZE = 640
ORIGIN = -5632
LOCAL = 0x02000000
WORLD = LOCAL | 0x800
PATH_CELL = 0xA5E9A03C
ROUTE_ROWS = (5, 12, 19)
APRON = 416


def route_tile(x, y):
    return (1 <= x < GRID - 1 and y in ROUTE_ROWS) or (x == 1 and 5 <= y <= 19)


def cell_seams(start, end):
    return [start, *range((start // 4096 + 1) * 4096, end, 4096), end]


def mesh_geometry():
    cells = defaultdict(list)
    strips = []
    for y in range(GRID):
        for x in range(GRID):
            if not route_tile(x, y):
                continue
            x0, y0 = ORIGIN + SIZE * x, ORIGIN + SIZE * y
            x1, y1 = x0 + SIZE, y0 + SIZE
            strips.append((x0, y0, x1, y1))
            if y in ROUTE_ROWS and x >= 2:
                strips.extend(((x0, y0-APRON, x1, y0), (x0, y1, x1, y1+APRON)))
            if x == 1 and not route_tile(x+1, y):
                strips.append((x1, y0, x1+APRON, y1))
    # Split the union at every strip edge and exterior cell boundary. Avoid
    # partial shared edges where a frontage strip meets a spine or road.
    xs = sorted({v for a, _, b, _ in strips for v in cell_seams(a, b)})
    ys = sorted({v for _, a, _, b in strips for v in cell_seams(a, b)})
    for left, right in zip(xs, xs[1:]):
        for bottom, top in zip(ys, ys[1:]):
            if not any(a <= left < right <= c and b <= bottom < top <= d
                       for a, b, c, d in strips):
                continue
            a, b = (left, bottom), (right, bottom)
            c, d = (right, top), (left, top)
            key = left // 4096, bottom // 4096
            cells[key].extend(((a, b, c), (a, c, d)))
    return cells


def mesh_form(cell):
    x, y = cell
    return LOCAL + 0xA00 + (y + 4) * 9 + x + 4


def path_cell(cell):
    x, y = cell
    return pack('<IIhh', PATH_CELL, WORLD, y, x)


def plugin_nav(plugin, field):
    meshes = mesh_geometry()
    edge_owners = defaultdict(list)
    for cell, faces in meshes.items():
        for index, triangle in enumerate(faces):
            for side in range(3):
                edge = tuple(sorted((triangle[side], triangle[(side + 1) % 3])))
                edge_owners[edge].append((cell, index, side))
    assert all(len(owners) <= 2 for owners in edge_owners.values())
    additions, info = {}, bytearray(field('NVER', pack('<I', 12)))
    for cell, faces in sorted(meshes.items(), key=lambda entry: mesh_form(entry[0])):
        vertices = sorted({point for triangle in faces for point in triangle})
        indices = {point: i for i, point in enumerate(vertices)}
        result = bytearray(pack('<I', 12) + path_cell(cell) + pack('<I', len(vertices)))
        result.extend(b''.join(pack('<fff', x, y, 258) for x, y in vertices))
        result.extend(pack('<I', len(faces)))
        portals = []
        for index, triangle in enumerate(faces):
            links, flags = [], 0
            for side in range(3):
                edge = tuple(sorted((triangle[side], triangle[(side + 1) % 3])))
                peer = next((owner for owner in edge_owners[edge]
                             if owner != (cell, index, side)), None)
                if peer is None:
                    links.append(-1)
                elif peer[0] == cell:
                    links.append(peer[1])
                else:
                    flags |= 1 << side
                    links.append(len(portals))
                    portals.append((mesh_form(peer[0]), peer[1]))
            result.extend(pack('<3H3h2H', *(indices[v] for v in triangle), *links, flags, 0))
        result.extend(pack('<I', len(portals)))
        result.extend(b''.join(pack('<IIh', 0, peer, target) for peer, target in portals))
        # No door links or cover. A one-bucket lookup contains the whole mesh.
        min_x, min_y = map(min, zip(*vertices))
        max_x, max_y = map(max, zip(*vertices))
        result.extend(pack('<III8fI', 0, 0, 1, max_x-min_x, max_y-min_y,
                           min_x, min_y, 258, max_x, max_y, 258, len(faces)))
        result.extend(pack(f'<{len(faces)}h', *range(len(faces))))
        additions[cell] = plugin.record('NAVM', field('NVNM', result), mesh_form(cell) & 0xFFFFFF)
        neighbors = sorted({peer for peer, _ in portals})
        center = ((min_x+max_x)/2, (min_y+max_y)/2, 258)
        nvmi = pack('<II4fI', mesh_form(cell), 0, *center, 0, len(neighbors))
        nvmi += b''.join(pack('<I', neighbor) for neighbor in neighbors)
        nvmi += pack('<IIB', 0, 0, 0) + path_cell(cell)
        info.extend(field('NVMI', nvmi))

    for y in range(GRID):
        for x in range(GRID):
            if route_tile(x, y):
                wx, wy = ORIGIN + SIZE*(x+.5), ORIGIN + SIZE*(y+.5)
                cell = int(wx // 4096), int(wy // 4096)
                data = field('NAME', pack('<I', 0x34)) + field('DATA', pack('<6f', wx,wy,258,0,0,0))
                additions[cell] += plugin.record('REFR', data, 0xB00 + y * GRID + x)
    navi = plugin.group('NAVI', 0, plugin.record('NAVI', info, 0x8F0))
    return additions, navi


def add_navigation(base, plugin, field):
    """Rebuild group lengths while preserving FormIDs and original terrain bytes."""
    additions, navi = plugin_nav(plugin, field)
    seen_cells = set()
    if not base.startswith(b'TES4'):
        raise ValueError('Expected a TES4 plugin')
    start = 24 + unpack_from('<I', base, 4)[0]
    masters = []
    offset = 24
    while offset < start:
        name, length = unpack_from('<4sH', base, offset)
        offset += 6
        if name == b'MAST':
            masters.append(base[offset:offset + length].rstrip(b'\0'))
        offset += length
    if masters not in ([b'Skyrim.esm'], [b'Skyrim.esm', b'HearthFires.esm']):
        raise ValueError('Unexpected Village Factory masters')
    input_local = len(masters) << 24

    def rewrite(start, end):
        position = start
        while position < end:
            tag, size, label, kind = unpack_from('<4sIII', base, position)
            stop = position + (size if tag == b'GRUP' else 24+size)
            if stop > end or stop <= position:
                raise ValueError('Invalid ESP record size')
            if tag == b'GRUP':
                if (kind == 0 and label == int.from_bytes(b'NAVI', 'little')) or (kind == 1 and label == 0x3C):
                    position = stop
                    continue
                children = b''.join(rewrite(position+24, stop))
                if kind in (1, 6, 8, 9, 10) and label >> 24 == input_local >> 24:
                    label = LOCAL | (label & 0xFFFFFF)
                if kind == 9 and LOCAL+0x900 <= label < LOCAL+0x951:
                    relative = label - LOCAL - 0x900
                    coord = relative%9-4, relative//9-4
                    if coord in additions:
                        seen_cells.add(coord)
                        children += additions[coord]
                plugin.count += 1
                if kind == 0 and label == int.from_bytes(b'WRLD', 'little'):
                    yield navi
                yield b'GRUP'+pack('<II', 24+len(children), label)+base[position+12:position+24]+children
            else:
                form = kind
                if (tag, form) == (b'WRLD', 0x3C) or (tag, form) == (b'CELL', 0xD74):
                    position = stop
                    continue
                if tag != b'NAVM' and not (tag == b'REFR' and input_local+0xB00 <= form < input_local+0xD40):
                    if form >> 24 != input_local >> 24:
                        raise ValueError('Expected a standalone Village Factory plugin')
                    # Only generated record payloads are accepted here. Their
                    # references point to Skyrim.esm. NAVM/NAVI are rebuilt.
                    if tag not in (b'WRLD', b'CELL', b'LAND', b'REFR', b'ACHR', b'GLOB', b'STAT', b'ACTI', b'NPC_'):
                        raise ValueError(f'Cannot migrate {tag!r}')
                    plugin.next_id = max(plugin.next_id, (form & 0xFFFFFF)+1)
                    plugin.count += 1
                    yield base[position:position+12] + pack('<I', LOCAL | (form & 0xFFFFFF)) + base[position+16:stop]
            position = stop
    content = b''.join(rewrite(start, len(base)))
    if seen_cells != additions.keys():
        raise ValueError('Missing cells for route network')
    return plugin.header() + content
