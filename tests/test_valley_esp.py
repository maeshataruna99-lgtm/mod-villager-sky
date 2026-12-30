import sys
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

        self.assertEqual(masters, ["Skyrim.esm"])

        # Core forms referenced by native C++ (World.cpp / Plugin.cpp)
        self.assertEqual(found_forms.get(0x01000800), (b"WRLD", "VF_Birchwater"))
        self.assertEqual(found_forms.get(0x01000810), (b"GLOB", "VF_SettlementExists"))
        self.assertEqual(found_forms.get(0x01000811), (b"STAT", "VF_FieldWheat"))
        self.assertIn(0x01000802, found_forms)  # Entry marker

        # 25 buildable cell anchors (0x820..0x838)
        for idx in range(25):
            self.assertIn(0x01000820 + idx, found_forms, f"Missing anchor {0x820 + idx:#x}")

        # 8 vanilla-template resident NPCs with zero per-NPC scripts (VMAD)
        for idx in range(8):
            fid = 0x01000850 + idx
            self.assertEqual(found_forms.get(fid), (b"NPC_", f"VF_Resident{idx:02}"))
        self.assertEqual(npc_vmads, [], "Resident NPCs must not carry per-NPC VMAD scripts")

        # 1 persistent root cell + 81 exterior cells (9x9) with 81 LAND records
        self.assertEqual(cell_count, 82)
        self.assertEqual(land_count, 81)


if __name__ == "__main__":
    unittest.main()
