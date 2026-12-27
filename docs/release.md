# Native module release procedure

Target for this test cycle is PixInsight 1.9.6 on Apple Silicon. The native module is experimental. Only the local build has been staged. Never publish a LOCAL-ONLY archive.

## Build and test

You need a Mac with Apple Silicon, PixInsight 1.9.6, CMake 3.22 or later and the Xcode Command Line Tools. The PCL sources and headers come with PixInsight. The first script compiles them into `.build/pcl` in a few minutes and only reads the installation. Run from the repository root.

```sh
tools/build_pcl.sh /Applications/PixInsight
cmake -S . -B .build/native080 -DCMAKE_BUILD_TYPE=Release -DPCL_ROOT=/Applications/PixInsight
cmake --build .build/native080 --parallel
ctest --test-dir .build/native080 --output-on-failure --no-tests=error
mkdir -p dist/native-0.8.0
cp .build/native080/AstroTrails-pxm.dylib dist/native-0.8.0/
```

The optional replay executable takes a registered XISF directory, a saved session and its pre-review CSV. It compares catalog and review data without redetecting.

## Sign and stage

Use **Script → Development → CodeSign** on the staged dylib, or the command below. PixInsight asks for the password of the keys file. Never pass it on the command line.

```sh
/Applications/PixInsight/PixInsight.app/Contents/MacOS/PixInsight --sign-module-file="$PWD/dist/native-0.8.0/AstroTrails-pxm.dylib" --xssk-file=/path/to/keys.xssk
```

Keep the matching AstroTrails-pxm.xsgn beside it. Rebuilding or changing the module requires signing again. The macOS codesign test is independent.

PixInsight rejects modules without a valid signature, and there is no setting to allow them. A local signing identity (**Edit → Local Signing Identity**) only works on computers with the same PixInsight license. That is enough to build and use the module yourself. Distribution requires a [Certified PixInsight Developer](https://pixinsight.com/security/cpd-rules/) identity. Apply with **Script → Development → SubmitCPD**. Signatures become valid for everyone after PixInsight distributes the updated developer database. Keep keys, license data, test sessions, photos and personal paths out of the archive.

For a private smoke test run `python3 tools/package.py .build/native080`. The archive contains only the module, signature, licenses, notices and guides. It is separate from the legacy JavaScript distribution. Verify the SHA-256 sidecar from dist with `shasum -a 256 -c ARCHIVE.zip.sha256`.

For public testing use a certified distribution signature and add `--certified-database /Applications/PixInsight/etc/security/certified-developers.xcdev`. This checks signer metadata only. PixInsight must validate the actual binary and signature. Review macOS distribution requirements separately. Do not bypass security warnings.

## Clean installation and rollback

1. Save work and sessions. Use a clean test installation with no older AstroTrails registered. Extract the archive to a permanent, versioned directory.
2. In Process → Modules → Install Modules, select that directory, search and inspect the module version and signature. Install only if PixInsight accepts both. Restart and check that exactly one AstroTrails loads.
3. For public readiness repeat with a different license without the local identity. Record the OS, PixInsight build, module version and archive hash.
4. Test registered folders, RGB and mono, reloading sessions, cancellation, invalid files, accepted-only output, alignment errors and unchanged pixels outside the mask. Verify that changing folders clears both selectors.
5. For rollback use the module management interface to uninstall the test version, restart, and reinstall the previous signed pair from its own directory. Keep both directories until the check is complete.

## GitHub review

Check the source tree and archive contents, update the status and limitations in both languages, attach the tested candidate and SHA-256 file to a draft release, and obtain approval before publication. Do not include registration samples, keys or sessions. The repository and binary distribution are separate. No automatic update feed is configured.
