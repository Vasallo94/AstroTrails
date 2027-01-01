# AstroTrails for PixInsight

[Español](README.es.md) · [User guide](docs/guide.md) · [Build and release](docs/release.md) · [Changelog](CHANGELOG.md) · [Contributing](CONTRIBUTING.md) · [Build status](https://github.com/Vasallo94/AstroTrails/actions/workflows/build.yml)

AstroTrails is a C++ module that recovers satellite and aircraft trails that disappear during stacking. It finds them in your registered exposures and adds them to your processed image with their color and relative brightness. It works offline and creates new images, leaving the originals untouched.

## Install

In PixInsight 1.9.6, open **Resources → Updates → Manage Repositories → Add** and paste this address once.

```text
https://raw.githubusercontent.com/Vasallo94/AstroTrails/main/updates/
```

Save the changes and run **Resources → Updates → Check for Updates**. Select **AstroTrails**, check the `Vasallo94` signature, click **Apply** and follow the prompts to restart PixInsight. Open **Process → AstroTrails → AstroTrails**. Future updates will use the same repository.

If you installed a manual copy, disable it first in **Process → Modules → Manage Modules** and restart PixInsight. If there is a signature warning, stop and check the URL and your PixInsight updates.

## Manual downloads

[**AstroTrails 0.9.0**](https://github.com/Vasallo94/AstroTrails/releases/tag/v0.9.0) is a public preview for PixInsight 1.9.6. **Enrique Vasallo** (`Vasallo94`), a Certified PixInsight Developer, signed all three modules.

| System | Download | Testing |
| --- | --- | --- |
| Windows x64 | [ZIP](https://github.com/Vasallo94/AstroTrails/releases/download/v0.9.0/AstroTrails-0.9.0-windows-x64-candidate.zip) · [SHA-256](https://github.com/Vasallo94/AstroTrails/releases/download/v0.9.0/AstroTrails-0.9.0-windows-x64-candidate.zip.sha256) | Automated tests passed. In-app testing pending. |
| Linux x64 | [ZIP](https://github.com/Vasallo94/AstroTrails/releases/download/v0.9.0/AstroTrails-0.9.0-linux-x64-candidate.zip) · [SHA-256](https://github.com/Vasallo94/AstroTrails/releases/download/v0.9.0/AstroTrails-0.9.0-linux-x64-candidate.zip.sha256) | Automated tests passed. In-app testing pending. |
| macOS 14 or later, Apple Silicon | [ZIP](https://github.com/Vasallo94/AstroTrails/releases/download/v0.9.0/AstroTrails-0.9.0-macOS-arm64-candidate.zip) · [SHA-256](https://github.com/Vasallo94/AstroTrails/releases/download/v0.9.0/AstroTrails-0.9.0-macOS-arm64-candidate.zip.sha256) | Installation and loading verified in PixInsight 1.9.6 build 1730. |

[Manual installation](#manual-installation) · [Submit a test report](https://github.com/Vasallo94/AstroTrails/issues/new?template=test_report.yml)

![Pleiades with thirty recovered trails](docs/images/m45-trails.jpg)

An aircraft over the Pleiades. The steady line is its red light. The white dashes are its strobes.

![Detail of an aircraft trail with red light and white strobes](docs/images/m45-aircraft.jpg)

## Use

1. Choose a folder of linear registered subs in **Process → AstroTrails → AstroTrails**. Run **Detect trails**, then validate at full resolution.
2. Review the candidates in green or RGB and accept the ones you want. Save a session to resume later. A CSV exports measurements and decisions.
3. Choose your stretched image and the matching linear integration. Create the composite, the trail layer and an editable mask in new views. Save them separately.

![AstroTrails panel reviewing an aircraft trail](docs/images/panel-en.jpg)

Each composite takes trails from a single target, filter and exposure time. For a second exposure time, use the first composite as the processed image and repeat with the matching integration.

## Manual installation

1. Save your work. If AstroTrails is already installed, disable it in **Process → Modules → Manage Modules** and restart PixInsight.
2. Download the ZIP for your system and extract it to a permanent folder. Keep the module (`.dll`, `.so` or `.dylib`) together with its own `AstroTrails-pxm.xsgn`. Use a separate folder for each platform.
3. Open **Process → Modules → Install Modules**, choose the folder and click **Search**. Check that PixInsight recognizes the signature from `Vasallo94`. If the identity is unknown, run **Resources → Updates → Check for Updates**, restart and search again.
4. Once the signature is valid, click **Install** and **restart PixInsight immediately**, before running any scripts. Open **Process → AstroTrails → AstroTrails**.

Windows and Linux require an x64 CPU with AVX2 and FMA. The macOS module carries a PixInsight signature. It has no Apple Developer ID signature or notarization. If your system blocks the module, keep security protections enabled and [report the problem](https://github.com/Vasallo94/AstroTrails/issues/new?template=bug_report.yml).

To stop receiving updates, remove the URL from **Manage Repositories**. Disable the module under **Process → Modules → Manage Modules**. For a manual installation, delete only the dedicated folder you created for that copy.

## Good to know

- Trails must be straight and at least 300 px long. Each group needs three or more frames.
- Color needs RGB frames, integration and processed image. Any mono input gives a grayscale layer.
- The processed image may be shifted by up to 16 px per axis or turned 180°. Align any other version first.
- Brightness follows a compressed curve. Reconstructed trails are illustrative and unsuitable for photometry or astrometry.
- The module writes only the session and CSV files you save, where you choose. It makes no network connections and launches no other programs.

Tested on three color-camera targets from one observer. Reports from Linux, Windows, other cameras, mono data and other scales are welcome in [Issues](https://github.com/Vasallo94/AstroTrails/issues/new/choose).

## License

AstroTrails is released under the [MIT license](LICENSE).

This product is based on software from the PixInsight project, developed by Pleiades Astrophoto and its contributors (https://pixinsight.com/). AstroTrails is an independent project. See [third-party notices](THIRD_PARTY_NOTICES.txt).
