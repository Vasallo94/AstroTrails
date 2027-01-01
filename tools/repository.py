"""Build and check a PixInsight update repository from pinned release assets."""
import argparse
import hashlib
from pathlib import Path
import re
from xml.etree import ElementTree as ET
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parents[1]
VERSION = re.search(r"project\(AstroTrails VERSION ([\d.]+)", (ROOT / "CMakeLists.txt").read_text())[1]
PLATFORMS = {
    "macOS-arm64": ("macosx", "arm64", "dylib"),
    "linux-x64": ("linux", "x64", "so"),
    "windows-x64": ("windows", "x64", "dll"),
}
SIGNER = "Vasallo94"
XRI = "updates.xri"


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def payload(source, platform):
    stem = f"AstroTrails-{VERSION}-{platform}-candidate"
    archive = source / (stem + ".zip")
    pinned = (ROOT / "tools" / "release.sha256").read_text().splitlines()
    digest = hashlib.sha256(archive.read_bytes()).hexdigest()
    require(f"{digest}  {archive.name}" in pinned, "Unexpected release asset: " + archive.name)
    module = "AstroTrails-pxm." + PLATFORMS[platform][2]
    signature = "AstroTrails-pxm.xsgn"
    files = {}
    with ZipFile(archive) as z:
        for name in (module, signature, "LICENSE", "THIRD_PARTY_NOTICES.txt"):
            key = stem + "/" + name
            require(z.namelist().count(key) == 1, "Missing or ambiguous source: " + key)
            folder = "bin/" if name in (module, signature) else "bin/AstroTrails/"
            files[folder + name] = z.read(key)
    sig = ET.fromstring(files["bin/" + signature]).find("{http://www.pixinsight.com/xsgn}Signature")
    require(sig is not None and sig.get("developerId") == SIGNER and
            sig.findtext("{*}CodeSignature", "").strip(), "Unexpected module signer")
    return files


def build(source, dest, date):
    from datetime import datetime
    require(re.fullmatch(r"[0-9]{8}", date) and datetime.strptime(date, "%Y%m%d").year >= 2010,
            "Expected UTC release date YYYYMMDD")
    packages = {p: payload(source, p) for p in PLATFORMS}
    dest.mkdir(parents=True, exist_ok=False)
    root = ET.Element("xri", version="1.0")
    ET.SubElement(ET.SubElement(root, "description"), "p").text = "AstroTrails by Enrique Vasallo"
    tag = date + "-astrotrails"
    meta = ET.SubElement(root, "metadata", id=tag, releaseDate=date)
    ET.SubElement(meta, "title").text = f"AstroTrails {VERSION} (preview)"
    desc = ET.SubElement(meta, "description")
    ET.SubElement(desc, "p").text = "Recover satellite and aircraft trails from registered exposures."
    ET.SubElement(desc, "p").text = "Recupera trazas de satélites y aviones en tomas registradas."
    for p, (os, arch, ext) in PLATFORMS.items():
        name = f"AstroTrails-{VERSION}-{p}.zip"
        with ZipFile(dest / name, "x") as z:
            for path, data in packages[p].items():
                entry = ZipInfo(path, (2026, 1, 1, 0, 0, 0))
                entry.create_system = 3
                entry.external_attr = (0o100755 if path.endswith("." + ext) else 0o100644) << 16
                z.writestr(entry, data, compress_type=ZIP_DEFLATED, compresslevel=9)
        node = ET.SubElement(root, "platform", os=os, arch=arch, version="1.9.6:1.9.6")
        ET.SubElement(node, "package", fileName=name, type="module", metadata=tag,
                      sha1=hashlib.sha1((dest / name).read_bytes()).hexdigest())
    ET.indent(root, space="   ")
    ET.ElementTree(root).write(dest / XRI, encoding="UTF-8", xml_declaration=True)
    verify(source, dest, signed=False)


def verify(source, dest, signed=True):
    # PixInsight appends an XML sibling to xri. Its own updater verifies authenticity.
    text = (dest / XRI).read_text(encoding="utf-8-sig")
    parts = ET.fromstring("<document>" + re.sub(r"^<\?xml[^>]+\?>", "", text) + "</document>")
    require([e.tag for e in parts] == (["xri", "Signature"] if signed else ["xri"]),
            "Unexpected XRI structure or missing signature")
    if signed:
        require(parts[1].get("developerId") == SIGNER and (parts[1].text or "").strip(),
                "Unexpected repository signer")
    root = parts[0]
    meta = root.find("metadata")
    require(root.get("version") == "1.0" and meta is not None and meta.get("releaseDate")
            and len(root.findall("platform")) == len(PLATFORMS), "Invalid XRI metadata")
    require(all(e.tag in {"xri", "description", "p", "metadata", "title", "platform", "package"}
                and "remove" not in e.attrib for e in root.iter()), "Unexpected XRI directive")
    for p, (os, arch, ext) in PLATFORMS.items():
        nodes = [n for n in root.findall("platform") if n.attrib ==
                 {"os": os, "arch": arch, "version": "1.9.6:1.9.6"}]
        require(len(nodes) == 1 and len(nodes[0]) == 1, "Invalid target: " + p)
        package = nodes[0][0]
        name = f"AstroTrails-{VERSION}-{p}.zip"
        path = dest / name
        require(package.tag == "package" and not path.is_symlink() and package.attrib ==
                {"fileName": name, "type": "module", "metadata": meta.get("id"),
                 "sha1": hashlib.sha1(path.read_bytes()).hexdigest()}, "Invalid package: " + p)
        expected = payload(source, p)
        with ZipFile(path) as z:
            require(sorted(z.namelist()) == sorted(expected), "Unexpected deployment paths")
            for entry in z.infolist():
                mode = 0o100755 if entry.filename.endswith("." + ext) else 0o100644
                require(entry.external_attr >> 16 == mode and z.read(entry) == expected[entry.filename],
                        "Content or permission mismatch: " + entry.filename)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="directory with the three candidate ZIPs")
    parser.add_argument("dest", type=Path)
    parser.add_argument("--build", metavar="YYYYMMDD", help="create a fresh unsigned staging directory")
    args = parser.parse_args()
    if args.build:
        build(args.source, args.dest, args.build)
        print("Verified three packages. Sign", args.dest / XRI)
    else:
        verify(args.source, args.dest)
        print("Verified contents and signer metadata. Validate signature in PixInsight.")
