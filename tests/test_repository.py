"""Repository tests use inert module data, with no signing keys or network."""
import hashlib
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
from zipfile import ZipFile

from tools import repository as repo


class RepositoryTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.dest = self.root / "feed"
        self.src = self.root / "assets"
        self.src.mkdir()
        (self.root / "tools").mkdir()
        self.enterContext(patch.object(repo, "ROOT", self.root))
        sums = []
        for platform, (_, _, ext) in repo.PLATFORMS.items():
            name = f"AstroTrails-{repo.VERSION}-{platform}-candidate"
            path = self.src / (name + ".zip")
            with ZipFile(path, "w") as z:
                z.writestr(name + "/AstroTrails-pxm." + ext, b"example")
                z.writestr(name + "/AstroTrails-pxm.xsgn",
                           '<xsgn xmlns="http://www.pixinsight.com/xsgn">'
                           '<Signature developerId="Vasallo94"><CodeSignature>example</CodeSignature>'
                           '</Signature></xsgn>')
                z.writestr(name + "/LICENSE", "license")
                z.writestr(name + "/THIRD_PARTY_NOTICES.txt", "notices")
                z.writestr(name + "/private.xssk", "must never be included")
            sums.append(hashlib.sha256(path.read_bytes()).hexdigest() + "  " + path.name)
        (self.root / "tools/release.sha256").write_text("\n".join(sums))
        repo.build(self.src, self.dest, "20270101")

    def test_only_expected_files(self):
        for p, (_, _, ext) in repo.PLATFORMS.items():
            with ZipFile(self.dest / f"AstroTrails-{repo.VERSION}-{p}.zip") as z:
                self.assertEqual(set(z.namelist()), {"bin/AstroTrails-pxm." + ext,
                    "bin/AstroTrails-pxm.xsgn", "bin/AstroTrails/LICENSE",
                    "bin/AstroTrails/THIRD_PARTY_NOTICES.txt"})

    def test_unsigned_not_ready(self):
        with self.assertRaises(ValueError):
            repo.verify(self.src, self.dest)

    def test_no_overwrite(self):
        with self.assertRaises(FileExistsError):
            repo.build(self.src, self.dest, "20270101")

    def test_corrupt_source(self):
        next(self.src.glob("*.zip")).write_bytes(b"bad")
        with self.assertRaises(ValueError):
            repo.build(self.src, self.root / "other", "20270101")

    def test_corrupt_update(self):
        next(self.dest.glob("*.zip")).write_bytes(b"bad")
        with self.assertRaises(ValueError):
            repo.verify(self.src, self.dest, signed=False)

    def test_wrong_platform(self):
        path = self.dest / repo.XRI
        path.write_text(path.read_text().replace("arm64", "x64"))
        with self.assertRaises(ValueError):
            repo.verify(self.src, self.dest, signed=False)

    def test_cannot_remove_files(self):
        path = self.dest / repo.XRI
        path.write_text(path.read_text().replace("<package ", '<package remove="bin/item" '))
        with self.assertRaises(ValueError):
            repo.verify(self.src, self.dest, signed=False)
