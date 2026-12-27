# AstroTrails for PixInsight

[![Build](https://github.com/Vasallo94/AstroTrails/actions/workflows/build.yml/badge.svg)](https://github.com/Vasallo94/AstroTrails/actions/workflows/build.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![PixInsight 1.9.6](https://img.shields.io/badge/PixInsight-1.9.6-informational)](https://pixinsight.com/)

[Español](README.es.md) · [User guide](docs/guide.md) · [Build and release](docs/release.md) · [Changelog](CHANGELOG.md) · [Contributing](CONTRIBUTING.md)

Stacking removes the satellites and aircraft that crossed your exposures. AstroTrails finds them in the registered subs and draws them back over your finished picture, with their real color and relative brightness.

![Pleiades with thirty recovered trails](docs/images/m45-trails.jpg)

An aircraft over the Pleiades. The steady line is its red light. The white dashes are its strobes.

![Detail of an aircraft trail with red light and white strobes](docs/images/m45-aircraft.jpg)

AstroTrails is an experimental C++ module for PixInsight 1.9.6. It works offline and never modifies your files or open images.

| System | Status |
| --- | --- |
| macOS 14 or later, Apple Silicon | Tested in PixInsight |
| Linux x64 | Passes the automated tests. Not yet tried in PixInsight |
| Windows x64 | Passes the automated tests. Not yet tried in PixInsight |

## Use

1. Choose a folder of linear registered subs in **Process → AstroTrails → AstroTrails**. Run **Detect trails**, then validate at full resolution.
2. Review the candidates in green or RGB and accept the ones you want. Save a session to resume later. A CSV exports measurements and decisions.
3. Choose your stretched image and the matching linear integration. Create the composite, the trail layer and an editable mask in new views. Save them separately.

![AstroTrails panel reviewing an aircraft trail](docs/images/panel-en.jpg)

Each composite takes trails from a single target, filter and exposure time. For a second exposure time, use the first composite as the processed image and repeat with the matching integration.

## Install

PixInsight only loads modules signed by a certified developer or by the owner of the license on that computer. A signed download will be published under [Releases](https://github.com/Vasallo94/AstroTrails/releases) once certification is complete. Until then you can [build the module](docs/release.md) and sign it with your own local identity.

With a signed package:

1. Unzip it in a permanent folder. Keep the module (`AstroTrails-pxm` ending in `.dylib`, `.so` or `.dll`) and `AstroTrails-pxm.xsgn` together.
2. In PixInsight open **Process → Modules → Install Modules**, choose the folder, press **Search** and then **Install**.
3. Restart PixInsight before doing anything else. PixInsight 1.9.6 can close unexpectedly if a script runs between installing the module and restarting.

To update, disable the old version in **Process → Modules → Manage Modules**, restart PixInsight and install the new one. Save your work first.

To uninstall, select AstroTrails in **Process → Modules → Manage Modules**, then delete the folder.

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
