import collections
import struct
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import master_records
import valley
import valley_nav


def read_mesh(data):
    version, crc, world, y, x = struct.unpack_from('<IIIhh', data)
    if (version, crc, world) != (12, 0xA5E9A03C, 0x02000800):
        raise ValueError('Wrong navmesh header')
    stream = memoryview(data)
    offset = 16

    def count():
        nonlocal offset
        size, = struct.unpack_from('<I', stream, offset)
        offset += 4
        return size

    def items(fmt):
        nonlocal offset
        n = count()
        size = struct.calcsize(fmt)*n
        values = list(struct.iter_unpack(fmt, stream[offset:offset+size]))
        offset += size
        return values

    vertices = items('<3f')
    triangles = items('<3H3h2H')
    portals = items('<IIh')
    if count() or count() or count() != 1:
        raise ValueError('Unexpected door, cover or lookup structure')
    offset += 32
    bucket = items('<h')
    if bucket != [(i,) for i in range(len(triangles))] or offset != len(stream):
        raise ValueError('Triangle lookup mismatch')
    return (x, y), vertices, triangles, portals


class TestValleyNavigation(unittest.TestCase):
    path = ROOT / 'out/VillageFactory-v1/VillageFactory.esp'

    def test_compiled_routes_have_reciprocal_portals_and_connected_triangles(self):
        meshes, markers, info = {}, {}, set()
        for tag, key, _, fields, ancestry in master_records.records(
            self.path, {b'NAVM', b'NAVI', b'REFR'}
        ):
            if tag == b'NAVM':
                coords, verts, triangles, portals = read_mesh(master_records.first(fields, b'NVNM'))
                self.assertEqual(key, valley_nav.mesh_form(coords))
                self.assertEqual(ancestry[-1], (9, 0x02000900 + (coords[1]+4)*9 + coords[0]+4))
                meshes[key] = verts, triangles, portals
            elif tag == b'NAVI':
                info.update(struct.unpack_from('<I', row)[0] for row in fields[b'NVMI'])
            elif 0x02000B00 <= key < 0x02000D40:
                markers[key] = struct.unpack_from('<3f', master_records.first(fields, b'DATA'))

        self.assertGreater(len(meshes), 1)
        self.assertEqual(set(meshes), info)
        triangle_edges = {}
        for key, (verts, triangles, portals) in meshes.items():
            for index, tri in enumerate(triangles):
                points = [verts[i] for i in tri[:3]]
                self.assertGreater((points[1][0]-points[0][0])*(points[2][1]-points[0][1]) -
                                   (points[1][1]-points[0][1])*(points[2][0]-points[0][0]), 0)
                edges = {}
                for side, edge in enumerate(tri[3:6]):
                    if edge < 0:
                        continue
                    pair = (key, edge)
                    if tri[6] & 1 << side:
                        portal_type, peer, other = portals[edge]
                        self.assertEqual(portal_type, 0)
                        pair = (peer, other)
                    edges[pair] = frozenset((points[side], points[(side+1) % 3]))
                triangle_edges[key, index] = edges
        for owner, links in triangle_edges.items():
            for peer, seam in links.items():
                self.assertEqual(triangle_edges[peer].get(owner), seam)
        queue = collections.deque([next(iter(triangle_edges))])
        seen = set(queue)
        while queue:
            for peer in triangle_edges[queue.popleft()]:
                if peer not in seen:
                    seen.add(peer)
                    queue.append(peer)
        self.assertEqual(seen, set(triangle_edges))

        expected = {
            0x02000B00 + 24*y + x: (-5632+(x+.5)*640, -5632+(y+.5)*640, 258)
            for y in range(24) for x in range(24) if valley_nav.route_tile(x,y)
        }
        self.assertEqual(markers, expected)

    def test_in_place_regeneration_preserves_form_ids_and_bytes(self):
        compiled = self.path.read_bytes()
        self.assertEqual(valley_nav.add_navigation(compiled, valley.Plugin(), valley.field), compiled)

    def test_service_apron_reaches_beds_and_workstations(self):
        meshes = {}
        for tag, _, _, fields, _ in master_records.records(self.path, {b'NAVM'}):
            coord, vertices, triangles, _ = read_mesh(master_records.first(fields, b'NVNM'))
            meshes[coord] = [[vertices[i] for i in face[:3]] for face in triangles]

        def covers(x, y):
            for triangle in meshes.get((int(x // 4096), int(y // 4096)), []):
                if all((b[0]-a[0])*(y-a[1]) - (b[1]-a[1])*(x-a[0]) >= 0
                       for a, b in zip(triangle, triangle[1:]+triangle[:1])):
                    return True
            return False

        left = valley_nav.ORIGIN + 12*valley_nav.SIZE
        front = valley_nav.ORIGIN + 13*valley_nav.SIZE
        for bed in (left+480, left+800):
            self.assertTrue(covers(bed, front+264))
        self.assertTrue(covers(left+960, front+220))
        self.assertTrue(covers(valley_nav.ORIGIN+2*valley_nav.SIZE+220, front+valley_nav.SIZE))
        self.assertFalse(covers(left+400, front+480))
