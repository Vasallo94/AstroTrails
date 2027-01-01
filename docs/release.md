# Build and release

AstroTrails targets PixInsight 1.9.6, on macOS arm64, Linux x64 and Windows x64. Never publish a LOCAL-ONLY archive.

## Build and test

You need Git, CMake 3.22 or later and the compiler for your system: the Xcode Command Line Tools on a Mac with Apple Silicon, GCC 12 or later on Linux x64, or Visual Studio 2022 on Windows x64. The first two commands download the public PCL release and compile it into `.build/pcl`. Every system uses the same PCL commit. Run from the repository root.

```sh
cmake -S tools/pcl -B .build/pcl -DCMAKE_BUILD_TYPE=Release
cmake --build .build/pcl --config Release --parallel
cmake -S . -B .build/release -DCMAKE_BUILD_TYPE=Release
cmake --build .build/release --config Release --parallel
ctest --test-dir .build/release -C Release --output-on-failure --no-tests=error
mkdir -p dist/0.9.0/macOS-arm64
cp .build/release/AstroTrails-pxm.dylib dist/0.9.0/macOS-arm64/
```

The Build workflow in GitHub Actions does the same on the three systems and keeps the unsigned modules as artifacts. Download the Linux and Windows modules from the run of the released commit into `dist/0.9.0/linux-x64/` and `dist/0.9.0/windows-x64/`. They have not been loaded in PixInsight yet.

The optional replay executable takes a registered XISF directory, a saved session and its pre-review CSV. It compares catalog and review data without redetecting.

## Sign and stage

Use **Script → Development → CodeSign** on each staged module, or the command below. One key can sign the `.dylib`, `.so` and `.dll` files from the same computer. PixInsight asks for the password of the keys file. Never pass it on the command line.

```sh
/Applications/PixInsight/PixInsight.app/Contents/MacOS/PixInsight --sign-module-file="$PWD/dist/0.9.0/macOS-arm64/AstroTrails-pxm.dylib" --xssk-file=/path/to/keys.xssk
```

Keep the matching AstroTrails-pxm.xsgn beside each module. Rebuilding or changing the module requires signing again. The macOS codesign test is independent.

PixInsight rejects modules without a valid signature, and there is no setting to allow them. A local signing identity (**Edit → Local Signing Identity**) only works on computers with the same PixInsight license. That is enough to build and use the module yourself. Distribution requires a [Certified PixInsight Developer](https://pixinsight.com/security/cpd-rules/) identity. Apply with **Script → Development → SubmitCPD**. Signatures become valid for everyone after PixInsight distributes the updated developer database. Keep keys, license data, test sessions, photos and personal paths out of the archive.

For a private smoke test run `python3 tools/package.py .build/release`. Only that folder counts as a local build. To package Linux or Windows, check out the released commit and pass the folder with the downloaded artifact instead. The script uses `gh attestation verify` and stops unless the Build workflow made that file from the same commit of `main`. The archive contains only the module, signature, licenses, notices and guides. Verify the SHA-256 sidecar from dist with `shasum -a 256 -c ARCHIVE.zip.sha256`.

For public testing use a certified distribution signature and add `--certified-database /Applications/PixInsight/etc/security/certified-developers.xcdev`. This checks signer metadata only. PixInsight must validate the actual binary and signature. Review macOS distribution requirements separately. Do not bypass security warnings.

## Manual archive testing and rollback

For the public installation path, follow the [repository instructions](../README.md#install-in-pixinsight-196). Use these steps to test a standalone release archive.

1. Save work and sessions. Use a clean test installation with no older AstroTrails registered. Extract the archive to a permanent, versioned directory.
2. In Process → Modules → Install Modules, select that directory, search and inspect the module version and signature. Install only if PixInsight accepts both. Restart and check that exactly one AstroTrails loads.
3. For public readiness repeat with a different license without the local identity. Record the OS, PixInsight build, module version and archive hash.
4. Test registered folders, RGB and mono, reloading sessions, cancellation, invalid files, accepted-only output, alignment errors and unchanged pixels outside the mask. Verify that changing folders clears both selectors.
5. For rollback use the module management interface to uninstall the test version, restart, and reinstall the previous signed pair from its own directory. Keep both directories until the check is complete.

## GitHub review

Check the source tree and archive contents, update the status and limitations in both languages, attach the tested candidate and SHA-256 file to a draft release, and obtain approval before publication. Do not include registration samples, keys or sessions.

## PixInsight update repository

The repository URL is `https://raw.githubusercontent.com/Vasallo94/AstroTrails/main/updates/`. It serves the signed index and relative packages directly. GitHub Releases keeps the manual installation archives. Release asset links redirect, which PixInsight disallows.

1. For a new release, check the project version in CMakeLists.txt, update the supported core range and preview label in tools/repository.py if needed, and keep the three reviewed candidate ZIPs under dist/candidates/. Record their SHA-256 values from the reviewed release in tools/release.sha256. Never repackage a local-only build.
2. Run `python3 -m unittest tests.test_package tests.test_repository`. Then run `python3 tools/repository.py dist/candidates dist/repository --build YYYYMMDD` with the UTC release date and a fresh destination. The builder checks the release pins and signer metadata. It copies only each module, its signature and the license notices. Each package targets one OS and architecture. XRI requires SHA-1 for update archive checksums.
3. In **Script → Development → CodeSign**, choose only the generated updates.xri. Use the folder button to select the certified keys file and enter the password locally. Click **Run**. Every change to the index requires a new signature.
4. Run `python3 tools/repository.py dist/candidates dist/repository` and inspect the archive listings. The check verifies contents and signature metadata. PixInsight must validate the actual signatures. Keep the backup ending in ~, signing keys and manual ZIPs out of updates/.
5. Copy the three versioned ZIPs and the signed updates.xri into updates/. Preserve exact bytes. Keep older versioned files available for clients with cached indexes. Never change an archive under a previously published name.
6. After approval, test the branch-specific raw URL with a trailing slash in an isolated PixInsight installation. Check that the signed update shows the expected version, that exactly one platform package applies and that existing files are preserved. Avoid duplicate manual installations. Remove the test URL when done.
7. After merging, check all four production URLs without following redirects, compare downloads against the local files, and repeat **Check for Updates** with the stable URL. Record OS, build, installed module version and test result separately. Removing the repository stops update discovery and does not uninstall a module.
