import sys
import struct
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))

import master_records  # noqa: E402
import valley  # noqa: E402


class TestValleyGenerator(unittest.TestCase):
    def test_plateau_altitude_is_flat(self):
        # Buildable parcel centered around (2048, 2048) away from the river should be flat at height 32.
        for x in (0, 2048, 4096, 6000):
            for y in (0, 2048, 4096, 6000):
                self.assertEqual(valley.altitude(x, y), 32, f"Expected flat altitude at ({x},{y})")

    def test_river_bed_is_depressed(self):
        rx = valley.river(2048)
        self.assertLess(valley.altitude(rx, 2048), 0)

    def test_plugin_header_packing(self):
        p = valley.Plugin()
        rec = p.record("GLOB", valley.text("EDID", "VF_Test"), 0x810)
        self.assertTrue(rec.startswith(b"GLOB"))
        hdr = p.header()
        self.assertTrue(hdr.startswith(b"TES4"))
        self.assertIn(b"Skyrim.esm\0", hdr)


class TestCompiledEsp(unittest.TestCase):
    ESP_PATH = ROOT / "out" / "VillageFactory-v1" / "VillageFactory.esp"

    def test_esp_exists_and_parses_required_forms(self):
        self.assertTrue(self.ESP_PATH.is_file(), f"Missing {self.ESP_PATH}")

        wanted = {b"TES4", b"WRLD", b"GLOB", b"STAT", b"NPC_", b"CELL", b"LAND", b"REFR"}
        found_forms = {}
        npc_vmads = []
        cell_count = 0
        land_count = 0
        masters = []

        for kind, key, flags, fields, _ in master_records.records(self.ESP_PATH, wanted):
            if kind == b"TES4":
                masters = [m.rstrip(b"\0").decode("ascii", errors="replace") for m in fields.get(b"MAST", [])]
            elif kind == b"CELL":
                cell_count += 1
            elif kind == b"LAND":
                land_count += 1
            elif kind == b"NPC_":
                if b"VMAD" in fields:
                    npc_vmads.append(key)
            found_forms[key] = (kind, master_records.editor(fields))

        self.assertEqual(masters, ["Skyrim.esm", "HearthFires.esm"])
        self.assertTrue(all(key >> 24 == 2 for key in found_forms if key != 0))

        # Core forms referenced by native C++ (World.cpp / Plugin.cpp)
        self.assertEqual(found_forms.get(0x02000800), (b"WRLD", "VF_Birchwater"))
        self.assertEqual(found_forms.get(0x02000810), (b"GLOB", "VF_SettlementExists"))
        self.assertEqual(found_forms.get(0x02000811), (b"STAT", "VF_FieldWheat"))
        self.assertIn(0x02000802, found_forms)  # Entry marker
        self.assertEqual(found_forms.get(0x02000804), (b"REFR", "VF_ValeMapMarker"))
        self.assertNotIn(0x02000805, found_forms)

        # 25 buildable cell anchors (0x820..0x838)
        for idx in range(25):
            self.assertIn(0x02000820 + idx, found_forms, f"Missing anchor {0x820 + idx:#x}")

        # 8 vanilla-template resident NPCs with zero per-NPC scripts (VMAD)
        for idx in range(8):
            fid = 0x02000850 + idx
            self.assertEqual(found_forms.get(fid), (b"NPC_", f"VF_Resident{idx:02}"))
        self.assertEqual(npc_vmads, [], "Resident NPCs must not carry per-NPC VMAD scripts")

        # One persistent Birchwater cell and 81 exterior cells with terrain.
        self.assertEqual(cell_count, 82)
        self.assertEqual(land_count, 81)

    def test_world_metadata_matches_native_grid(self):
        cell_coords = {}
        land_by_cell = {}
        anchors = {}
        for kind, key, _, fields, groups in master_records.records(
            self.ESP_PATH, {b"CELL", b"LAND", b"REFR"}
        ):
            if kind == b"CELL" and key != 0x02000801:
                cell_coords[key] = struct.unpack_from("<ii", master_records.first(fields, b"XCLC"))
            elif kind == b"LAND":
                height = master_records.first(fields, b"VHGT")
                self.assertEqual(len(height), 1096)
                first_height, = struct.unpack_from("<f", height)
                delta = struct.unpack_from("<1089b", height, 4)
                rows = []
                for y in range(33):
                    row = []
                    elevation = rows[-1][0] if rows else first_height
                    for x in range(33):
                        elevation += delta[y * 33 + x]
                        row.append(elevation)
                    rows.append(row)
                land_by_cell[groups[-1][1]] = rows
            elif 0x02000820 <= key <= 0x02000838:
                anchors[key] = struct.unpack("<6f", master_records.first(fields, b"DATA"))

        land = {xy: land_by_cell[key] for key, xy in cell_coords.items()}
        self.assertEqual(len(land), 81)
        for (x, y), heights in land.items():
            if (x + 1, y) in land:
                self.assertEqual([row[-1] for row in heights], [row[0] for row in land[x + 1, y]])
            if (x, y + 1) in land:
                self.assertEqual(heights[-1], land[x, y + 1][0])
        for index in range(25):
            x, y = index % 5 - 2, index // 5 - 2
            self.assertEqual(anchors[0x02000820 + index][:3], (x * 4096 + 2048, y * 4096 + 2048, 272))
        for x in range(-5632, 9729, 128):
            for y in range(-5632, 9729, 128):
                self.assertEqual(land[x // 4096, y // 4096][(y % 4096) // 128][(x % 4096) // 128], 32)

    def test_map_markers_are_visible_and_fast_travelable(self):
        markers = {}
        for kind, key, _, fields, _ in master_records.records(self.ESP_PATH, {b"REFR"}):
            if b"XMRK" in fields:
                markers[key] = fields
        self.assertEqual(set(markers.keys()), {0x02000804})
        for fid, fields in markers.items():
            self.assertIn(b"XMRK", fields, f"Missing XMRK on {fid:#x}")
            self.assertEqual(master_records.first(fields, b"FNAM"), b"\x03", f"Expected Visible+CanTravel on {fid:#x}")

    def test_vale_worldspace_uses_tamriel_parent_map_only(self):
        wrlds = {}
        for kind, key, _, fields, _ in master_records.records(self.ESP_PATH, {b"WRLD"}, {b"WRLD"}):
            wrlds[key] = fields
        self.assertIn(0x02000800, wrlds)
        vale = wrlds[0x02000800]
        self.assertEqual(struct.unpack("<I", master_records.first(vale, b"WNAM"))[0], 0x3C)
        self.assertEqual(struct.unpack("<H", master_records.first(vale, b"PNAM"))[0], 0x0004)
        self.assertEqual(len(master_records.first(vale, b"ONAM")), 16)

    def test_environment_has_bridges_roads_and_wildlife(self):
        bridges = 0
        lamps = 0
        roads = 0
        wildlife = 0
        for kind, key, _, fields, _ in master_records.records(self.ESP_PATH, {b"REFR", b"ACHR"}):
            name_raw = master_records.first(fields, b"NAME")
            if len(name_raw) != 4:
                continue
            base = struct.unpack("<I", name_raw)[0]
            if kind == b"REFR":
                if base == 0x000CAD7B:  # BridgeShort01
                    bridges += 1
                elif base == 0x001097E7:  # RTLampPost01
                    lamps += 1
                elif base == 0x0007BA2C:  # WRIntCHFloorStoneMid01
                    roads += 1
            elif kind == b"ACHR":
                wildlife += 1
        self.assertEqual(bridges, 3)
        self.assertGreaterEqual(lamps, 12)
        self.assertGreaterEqual(roads, 150)
        self.assertEqual(wildlife, 14)

    def test_central_hub_has_only_universal_storage_and_notice_board(self):
        import math
        notice_acti = False
        storage_acti = False
        notice_pos = None
        storage_pos = None
        for kind, key, _, fields, _ in master_records.records(self.ESP_PATH, {b"ACTI", b"REFR"}):
            if kind == b"ACTI":
                if key == 0x02000812:
                    notice_acti = master_records.editor(fields) == "VF_NoticeBoardActi"
                elif key == 0x02000813:
                    storage_acti = master_records.editor(fields) == "VF_UniversalStorageActi"
            elif kind == b"REFR":
                data_raw = master_records.first(fields, b"DATA")
                if len(data_raw) != 24:
                    continue
                pos = struct.unpack("<6f", data_raw)[:3]
                if key == 0x02000806:
                    notice_pos = pos
                elif key == 0x02000807:
                    storage_pos = pos
        self.assertTrue(notice_acti)
        self.assertTrue(storage_acti)
        self.assertIsNotNone(notice_pos)
        self.assertIsNotNone(storage_pos)
        self.assertGreaterEqual(math.hypot(notice_pos[0] - storage_pos[0], notice_pos[1] - storage_pos[1]), 180.0)


if __name__ == "__main__":
    unittest.main()
