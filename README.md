# AstroTrails for PixInsight

[Español](README.es.md) · [User guide](docs/guide.md) · [Build and release](docs/release.md) · [Changelog](CHANGELOG.md) · [Contributing](CONTRIBUTING.md) · [Build status](https://github.com/Vasallo94/AstroTrails/actions/workflows/build.yml)

AstroTrails is a C++ module that recovers satellite and aircraft trails that disappear during stacking. It finds them in your registered exposures and adds them to your processed image with their color and relative brightness. It works offline and creates new images, leaving the originals untouched.

## Install in PixInsight 1.9.6

**AstroTrails 0.9.0** is a preview signed by Enrique Vasallo (`Vasallo94`), a Certified PixInsight Developer. PixInsight selects the package for your system. No ZIP download is needed.

Open **Resources → Updates → Manage Repositories → Add** and paste this URL once.

```text
https://raw.githubusercontent.com/Vasallo94/AstroTrails/main/updates/
```

1. Click **OK** in both dialogs. Open **Resources → Updates → Check for Updates**.
2. To install only AstroTrails, click **Unselect All** and double-click **AstroTrails 0.9.0 (preview)**. Look for a green check mark and `Verified. Certified developer: Vasallo94`. If verification fails, stop and check the URL.
3. Click **Apply** to download the package. Once the download finishes, save your work and quit PixInsight.
4. When prompted, leave **Restart PixInsight** checked and click **Yes**. After restart, open **Process → AstroTrails → AstroTrails**.

Future releases appear in **Check for Updates**. You can confirm installation under **Resources → Updates → View Installed Updates**.

**Compatibility.** Repository installation, restart and trail detection were verified on Apple Silicon with PixInsight 1.9.6 build 1730. macOS 14 or later is required. Windows and Linux require x64 with AVX2 and FMA. Both builds passed automated tests and still need in-app testing. [Submit a test report](https://github.com/Vasallo94/AstroTrails/issues/new?template=test_report.yml).

![Orion Nebula crossed by hundreds of recovered trails](docs/images/m42-trails.jpg)

The Orion Nebula with 412 trails from several nights.

![Horsehead Nebula with several families of diagonal trails](docs/images/ic434-trails.jpg)

The Horsehead Nebula with 67 trails.

![Pleiades with thirty recovered trails](docs/images/m45-trails.jpg)

The Pleiades with 30 trails.

An aircraft over the Pleiades. The steady line is its red light. The white dashes are its strobes.

![Detail of an aircraft trail with red light and white strobes](docs/images/m45-aircraft.jpg)

## Use

1. Choose a folder of linear registered subs in **Process → AstroTrails → AstroTrails**. Run **Detect trails**, then validate at full resolution.
2. Review the candidates in green or RGB and accept the ones you want. Save a session to resume later. A CSV exports measurements and decisions.
3. Choose your stretched image and the matching linear integration. Create the composite, the trail layer and an editable mask in new views. Save them separately.

![AstroTrails panel reviewing an aircraft trail](docs/images/panel-en.jpg)

Each composite takes trails from a single target, filter and exposure time. For a second exposure time, use the first composite as the processed image and repeat with the matching integration.

## Updates and deactivation

To stop receiving updates, remove the URL from **Manage Repositories**. To disable the module, uncheck it in **Process → Modules → Manage Modules**, click **Done** and restart PixInsight.

## Good to know

- The macOS module carries a PixInsight signature. It has no Apple Developer ID signature or notarization. If your system blocks the module, keep security protections enabled and [report the problem](https://github.com/Vasallo94/AstroTrails/issues/new?template=bug_report.yml).
- Trails must be straight and at least 300 px long. Each group needs three or more frames.
- Color needs RGB frames, integration and processed image. Any mono input gives a grayscale layer.
- The processed image may be shifted by up to 16 px per axis or turned 180°. Align any other version first.
- Brightness follows a compressed curve. Reconstructed trails are illustrative and unsuitable for photometry or astrometry.
- The module writes only the session and CSV files you save, where you choose. It makes no network connections and launches no other programs.

## License

AstroTrails is released under the [MIT license](LICENSE).

This product is based on software from the PixInsight project, developed by Pleiades Astrophoto and its contributors (https://pixinsight.com/). AstroTrails is an independent project. See [third-party notices](THIRD_PARTY_NOTICES.txt).
