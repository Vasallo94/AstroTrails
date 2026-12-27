# AstroTrails for PixInsight

[Español](README.es.md) · [Native module guide](docs/native-detection.md) · [Build and release](docs/release.md) · [MIT](LICENSE)

Stacking removes the satellites and aircraft that crossed your exposures. AstroTrails finds them in the registered subs and draws them back over your finished picture, with their real color and relative brightness.

![Pleiades with thirty recovered trails](docs/images/m45-trails.jpg)

An aircraft over the Pleiades. The steady line is its red light. The white dashes are its strobes.

![Detail of an aircraft trail with red light and white strobes](docs/images/m45-aircraft.jpg)

## Native module 0.8.0

Experimental C++ module for PixInsight 1.9.6 on Macs with Apple Silicon and macOS 14 or later. It works offline and never modifies your files or open images.

1. Choose a folder of linear registered subs in **Process → AstroTrails → AstroTrails**. Run **Detect trails**, then validate at full resolution.
2. Review the candidates in green or RGB and accept the ones you want. Save a session to resume later. A CSV exports measurements and decisions.
3. Choose your stretched image and the matching linear integration. Create the composite, the trail layer and an editable mask in new views. Save them separately.

![AstroTrails panel reviewing an aircraft trail](docs/images/panel-en.jpg)

Each composite takes trails from a single target, filter and exposure time. For a second exposure time, use the first composite as the processed image and repeat with the matching integration.

### Install

PixInsight only loads modules signed by a certified developer or by the owner of the license on that computer. A signed download will be published under [Releases](https://github.com/Vasallo94/AstroTrails/releases) once certification is complete. Until then you can [build the module](docs/release.md) and sign it with your own local identity.

With a signed package:

1. Unzip it in a permanent folder. Keep `AstroTrails-pxm.dylib` and `AstroTrails-pxm.xsgn` together.
2. In PixInsight open **Process → Modules → Install Modules**, choose the folder, press **Search** and then **Install**.

To update, disable the old version in **Process → Modules → Manage Modules**, restart PixInsight and install the new one. Save your work first.

To uninstall, select AstroTrails in **Process → Modules → Manage Modules**, then delete the folder.

### Good to know

- Trails must be straight and at least 300 px long. Each group needs three or more frames.
- Color needs RGB frames, integration and processed image. Any mono input gives a grayscale layer.
- The processed image may be shifted by up to 16 px per axis or turned 180°. Align any other version first.
- Brightness follows a compressed curve. Reconstructed trails are illustrative and unsuitable for photometry or astrometry.
- The module writes only the session and CSV files you save, where you choose. It makes no network connections and launches no other programs.

Tested on three color-camera targets from one observer. Reports from other cameras, mono data and scales are welcome in [Issues](https://github.com/Vasallo94/AstroTrails/issues). Include your PixInsight and macOS versions, image size and the message shown. Remove private paths and locations.

This product is based on software from the PixInsight project, developed by Pleiades Astrophoto and its contributors (https://pixinsight.com/). AstroTrails is an independent project. See [third-party notices](THIRD_PARTY_NOTICES.txt).

## Legacy Trazas script

[Guía en español](README.es.md) · [Legacy script releases](https://github.com/Vasallo94/AstroTrails/releases) · [MIT](LICENSE)

Recover trails that disappeared during stacking. Mark a moving object's path in a registered exposure and see it over your processed deep-sky image. You can combine trails from several exposures, inspect reconstructed gaps and keep the original files untouched.

**5.2.0 beta 1** · PJSR, PixInsight 1.9.6 with V8 · Tested on macOS ARM64. Other systems have yet to be verified. No external modules, catalogues or online services required.

## First composite

Unzip the release and keep `lib/` beside `Trazas.js`. Choose **Script → Execute Script File…** in PixInsight and open `Trazas.js`. The top-right menu switches between English and Spanish.

| Input | What to select |
| --- | --- |
| Processed image | Your stretched image, before cropping or resizing |
| Linear integration | A stack in which rejection removed the trail |
| Registered sub | A calibrated, aligned linear exposure that shows the trail |

Use single-image XISF, FITS or TIFF files. All must have the same dimensions and pixel scale. Use mono or debayered RGB without alpha. The two linear images must have matching registration and comparable brightness scales. The script samples green in RGB and the single channel in mono.

1. Choose **Mark on image**. The overview shows positive differences between the sub and the stack. Click near one end, then click the trail centre in the 1:1 detail. Repeat at the other end. Alternatively enter four zero-based coordinates, e.g. `120 350 1650 720`, measured from the top left.
2. Click **Add trail**. Change the sub or integration as needed and repeat. **Edit** moves an item back into the form. **Create** includes any coordinates still in the form. The queue lasts for this run only.
3. Start with zero offsets. If the processed base shifted, ΔX moves right and ΔY down in whole pixels, before optional 180° rotation. Other transformations require prior alignment.
4. Click **Create**. Inspect the three new 32-bit floating-point views at 1:1. Save your chosen versions separately in PixInsight.

| View | Contents |
| --- | --- |
| Montaje | Screen blend of the processed image and the reconstructed trails at the selected opacity |
| Trazas | Grayscale trail layer before opacity. Intersections retain the brighter contribution |
| Puentes | Brightness of explicit gap fills in the winning profile, zero elsewhere |

New views do not inherit the original metadata, WCS or embedded ICC profile. Check **Assign sRGB** only for a base already encoded in sRGB. This assigns a profile without converting colour values.

## Choosing a profile

- **Single trail (5.1)** measures local centre, brightness and width every 3 px around a smoothed profile. Aim for at least 100 px of clear trail. **Bridge short gaps** allows compatible model nodes up to 84 px apart. Disable it for flashing objects. The mask only marks explicit bridges over node intervals longer than 12 px. The rest of the profile is also modelled.
- **Separate branch (5.2)** searches for local peaks along each marked path independently. Mark each branch separately. Start with a 4 px radius and peak 0 for automatic estimation. Reduce the radius if a neighbouring line leaks in. For a known residual of 0.002, enter 2000. This mode skips explicit gap filling.
- If a trail is missing, check registration, exposure scale and endpoints. The console reports each segment in queue order. Very faint, wide, short, curved or saturated trails may fail. Split curves into straighter sections. Compare apparent flashes and star crossings with the original exposures.

**Scientific limits.** This is an illustrative reconstruction of accumulated paths. It requires manual selection and does not identify objects. Use original exposures for astrometry, photometry and timing. A blank bridge mask does not imply raw measurements.

## Development

Run `node --test tests/profiles.test.js` with Node.js 20+ from the repository root. Tests use synthetic signals and need no dependencies. PixInsight is required for the user interface and image I/O. To report issues, include platform, PixInsight build, image geometry, mode and steps. Remove private paths and location data from logs.
