import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
import build_installer


class TestInstaller(unittest.TestCase):
    def test_fomod_contains_only_selected_local_files(self):
        package = ROOT / 'out/VillageFactory-v1'
        with tempfile.TemporaryDirectory() as temp:
            target = Path(temp) / 'test.zip'
            build_installer.build(package, target)
            with ZipFile(target) as archive:
                self.assertIsNone(archive.testzip())
                expected = {*build_installer.PACKAGE_FILES, 'README.txt',
                            'fomod/info.xml', 'fomod/ModuleConfig.xml'}
                self.assertEqual(set(archive.namelist()), expected)
                config = ET.fromstring(archive.read('fomod/ModuleConfig.xml'))
                files = config.findall('requiredInstallFiles/file')
                mappings = [(entry.get('source').replace(chr(92), '/'),
                             entry.get('destination').replace(chr(92), '/'))
                            for entry in files]
                self.assertEqual(dict(mappings), {path: path for path in build_installer.PACKAGE_FILES})
                for src, dst in mappings:
                    self.assertEqual(archive.read(src), (package / dst).read_bytes())
