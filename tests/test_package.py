"""Packaging checks with inert files in a temporary directory."""
import hashlib
from pathlib import Path
import subprocess
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch
from zipfile import ZipFile

from tools import package


class PackageTests(unittest.TestCase):
    attested = True

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.commands = []
        for obj, name, value in [(package, "ROOT", self.root),
                                 (package.subprocess, "run", self.run_command)]:
            change = patch.object(obj, name, value)
            change.start()
            self.addCleanup(change.stop)
        self.source = self.root / "dist" / package.VERSION / "macOS-arm64"
        self.source.mkdir(parents=True)
        for doc in package.DOCS:
            path = self.root / doc
            path.parent.mkdir(exist_ok=True)
            path.write_text("test")
        (self.root / "README.md").write_text("![UI](docs/images/ui-en.jpg)")
        images = self.root / "docs/images"
        images.mkdir()
        (images / "ui-en.jpg").write_bytes(b"fixture")
        (images / "private.jpg").write_bytes(b"excluded")
        (self.source / "private.xssk").touch()
        self.build = self.root / ".build/release"
        self.build.mkdir(parents=True)
        for directory in (self.source, self.build):
            (directory / (package.NAME + ".dylib")).write_bytes(b"fixture")
        self.sig = self.source / (package.NAME + ".xsgn")
        self.sig.write_text('<xsgn xmlns="http://www.pixinsight.com/xsgn"><Signature developerId="local">'
                            '<CodeSignature>fixture</CodeSignature></Signature></xsgn>')
        self.db = self.root / "database"
        self.db.write_text('<xcdev xmlns="http://www.pixinsight.com/xcdev">'
                           '<Developer id="other" status="0"/></xcdev>\n<Checksum>fixture</Checksum>')

    def run_command(self, command, **options):
        self.commands.append(command[0])
        if command[0] == "gh" and not self.attested:
            raise subprocess.CalledProcessError(1, command)
        return SimpleNamespace(stdout="0" * 40)

    def test_local_only(self):
        package.stage(self.build, None, False)
        path, = (self.root / "dist").glob("*LOCAL-ONLY.zip")
        with ZipFile(path) as archive:
            names = archive.namelist()
            self.assertTrue(any(n.endswith("ui-en.jpg") for n in names))
            self.assertFalse(any("private" in n for n in names))
        self.assertEqual(hashlib.sha256(path.read_bytes()).hexdigest(),
                         path.with_suffix(".zip.sha256").read_text().split()[0])
        with self.assertRaises(SystemExit):
            package.stage(self.build, None, False)

    def test_other_systems(self):
        for ext, platform in ((".so", "linux-x64"), (".dll", "windows-x64")):
            build = self.root / platform
            source = self.root / "dist" / package.VERSION / platform
            for directory in (build, source):
                directory.mkdir()
                (directory / (package.NAME + ext)).write_bytes(b"fixture")
            (source / self.sig.name).write_bytes(self.sig.read_bytes())
            package.stage(build, None, False)
            path, = (self.root / "dist").glob(f"*{platform}-LOCAL-ONLY.zip")
            with ZipFile(path) as archive:
                self.assertTrue(any(n.endswith(ext) for n in archive.namelist()))

    def test_unverified_download_rejected(self):
        self.attested = False
        download = self.root / "download"
        self.build.rename(download)
        (download / "CMakeCache.txt").touch()  # Must not pass for a local build.
        with self.assertRaises(subprocess.CalledProcessError):
            package.stage(download, None, False)
        self.assertNotIn("ctest", self.commands)
        self.assertFalse(list((self.root / "dist").glob("*.zip")))

    def test_local_signer_rejected(self):
        with self.assertRaisesRegex(SystemExit, "Signer absent"):
            package.stage(self.build, self.db, True)

    def test_changed_binary(self):
        (self.build / (package.NAME + ".dylib")).write_bytes(b"changed")
        with self.assertRaisesRegex(SystemExit, "differs"):
            package.stage(self.build, None, False)

    def test_signature_required(self):
        self.sig.unlink()
        with self.assertRaisesRegex(SystemExit, "Missing regular file"):
            package.stage(self.build, None, False)
