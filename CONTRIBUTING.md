# Contributing

Bug reports, test results and code are welcome, in English or Spanish.

## Reports

Use the [issue forms](https://github.com/Vasallo94/AstroTrails/issues/new/choose). Results from Linux, Windows, mono cameras and other image scales are especially useful. Remove private paths and locations before you post logs, sessions or images. Report security problems [privately](SECURITY.md).

## Code

1. Open an issue first for anything larger than a small fix.
2. Build and test as described in [Build and release](docs/release.md).
3. Add or update a test when you change detection, validation or compositing. Tests use synthetic data. Do not commit photographs, sessions, keys or signatures.
4. Update both READMEs if you change something visible to users, and add a line to the [changelog](CHANGELOG.md).
5. Open a pull request against `main`. The builds for macOS, Linux and Windows must pass. Pull requests are squashed into one commit.

Code is C++20 with the PixInsight Class Library and no other dependencies. Keep code that depends on the operating system out of the detector, and make sure results are the same on every system. Interface text needs English and Spanish.

By contributing you agree to release your work under the [MIT license](LICENSE) and to follow the [code of conduct](CODE_OF_CONDUCT.md).
