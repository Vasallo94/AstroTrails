"""Stage a private installation test or a distribution candidate. Never upload."""
import argparse
import hashlib
from pathlib import Path
import re
import subprocess
from xml.etree import ElementTree as ET
import zipfile

ROOT = Path(__file__).resolve().parents[1]
VERSION = re.search(r"project\(AstroTrails VERSION ([\d.]+)", (ROOT / "CMakeLists.txt").read_text())[1]
NAME = "AstroTrails-pxm"
REPO = "Vasallo94/AstroTrails"
PLATFORMS = {".dylib": "macOS-arm64", ".so": "linux-x64", ".dll": "windows-x64"}
DOCS = ("LICENSE", "THIRD_PARTY_NOTICES.txt", "README.md", "README.es.md", "docs/guide.md", "docs/release.md")


def stage(build, database, distribution):
    found = [ext for ext in PLATFORMS if (build / (NAME + ext)).is_file()]
    if len(found) != 1:
        raise SystemExit("Expected one module in " + str(build))
    ext, = found
    platform = PLATFORMS[ext]
    source = ROOT / "dist" / VERSION / platform
    lib = source / (NAME + ext)
    sig = source / (NAME + ".xsgn")
    for path in (lib, sig):
        if path.is_symlink() or not path.is_file():
            raise SystemExit("Missing regular file: " + path.name)
    if lib.read_bytes() != (build / lib.name).read_bytes():
        raise SystemExit("Staged module differs from the tested build")
    if ext == ".dylib":
        subprocess.run(["codesign", "--verify", "--strict", lib], check=True)
        subprocess.run(["lipo", lib, "-verify_arch", "arm64"], check=True)
    # Trust only the local build folder, never what a download contains.
    if build.resolve() == (ROOT / ".build/release").resolve():
        subprocess.run(["ctest", "--test-dir", build, "--no-tests=error", "--output-on-failure"], check=True)
    else:
        # Accept only what the Build workflow made from this commit of main.
        commit = subprocess.run(["git", "-C", ROOT, "rev-parse", "HEAD"], check=True,
                                capture_output=True, text=True).stdout.strip()
        subprocess.run(["gh", "attestation", "verify", lib, "--repo", REPO,
                        "--signer-workflow", REPO + "/.github/workflows/build.yml",
                        "--source-ref", "refs/heads/main", "--source-digest", commit], check=True)
    # Check metadata only. PixInsight must validate the signature on installation.
    element = ET.parse(sig).find("{http://www.pixinsight.com/xsgn}Signature")
    if element is None or not element.get("developerId") or not element.findtext("{*}CodeSignature", "").strip():
        raise SystemExit("Incomplete PixInsight signature")
    if distribution:
        # PixInsight appends a Checksum element after the XCDEV root.
        raw = database.read_bytes()
        xml, end, trailer = raw.partition(b"</xcdev>")
        if not end or (trailer.strip() and ET.fromstring(trailer.strip()).tag != "Checksum"):
            raise SystemExit("Unexpected XCDEV format")
        known = ET.fromstring(xml + end).findall("{http://www.pixinsight.com/xcdev}Developer")
        if not any(d.get("id") == element.get("developerId") and d.get("status") == "0" for d in known):
            raise SystemExit("Signer absent or inactive in certified developer database")
    kind = "candidate" if distribution else "LOCAL-ONLY"
    name = f"AstroTrails-{VERSION}-{platform}-{kind}"
    archive = ROOT / "dist" / (name + ".zip")
    checksum = archive.with_suffix(".zip.sha256")
    files = {path.name: path for path in (lib, sig)}
    files.update({doc: ROOT / doc for doc in DOCS})
    for guide in ("README.md", "README.es.md"):
        for img in re.findall(r"!\[[^\]]*\]\(([^)]+)\)", files[guide].read_text()):
            if not re.fullmatch(r"docs/images/[a-z0-9-]+\.(jpg|png)", img):
                raise SystemExit("Unexpected documentation image path")
            files[img] = ROOT / img
    if archive.exists() or archive.is_symlink() or checksum.is_symlink():
        raise SystemExit("Archive exists or unsafe output path")
    if checksum.exists() or any(p.is_symlink() or not p.is_file() for p in files.values()):
        raise SystemExit("Existing checksum or missing/unsafe input")
    with zipfile.ZipFile(archive, "x", compression=zipfile.ZIP_DEFLATED) as out:
        for relative, path in files.items():
            out.write(path, name + "/" + relative)
    with zipfile.ZipFile(archive) as check:
        if check.testzip() or any(check.read(name + "/" + k) != v.read_bytes() for k,v in files.items()):
            raise SystemExit("Archive check failed")
    with checksum.open("x") as out:
        out.write(hashlib.sha256(archive.read_bytes()).hexdigest() + "  " + archive.name + "\n")
    print(archive)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--certified-database", type=Path,
                        help="Request a distribution candidate using the installed XCDEV file")
    args = parser.parse_args()
    stage(args.build, args.certified_database, args.certified_database is not None)
