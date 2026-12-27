# AstroTrails 0.8.0 — experimental detector and compositor

This experimental module inspects registered linear frames. It leaves the source images and open views unchanged. The native module and the older script have independent version numbers.

## Workflow

1. Open **Process → AstroTrails → AstroTrails**. Choose a directory of registered, debayered images at the same scale. Only the files immediately inside it are considered. The reader accepts a single mono or RGB image per file.
2. Check the target, filter, dimensions, channels and exposure groups. Use **Rescan** if the files have changed. The reader does not establish that the images are aligned. A missing target or filter can cause unrelated frames to be grouped together.
3. Choose **Detect trails**. There must be at least three readable frames in each group. Cancel stops between reads and preserves completed detections as partial results.
4. Review the filenames and endpoints. **Export CSV** writes a new file. Coordinates are zero-based, with the origin at the upper left of the registered image. The positive y axis points down. Endpoint order does not represent time. Coverage is the fraction of occupied 12-pixel intervals along a fitted line. Support counts contributing cells. Neither is a probability.
5. Optionally select **Validate at full resolution** (**Validar a resolución completa**). Keep the source folder unchanged. This second pass preserves all candidate rows and endpoints. Export before validation for the original eight-column CSV, or afterwards for the extra measurements. Cancellation leaves unprocessed rows marked `pending`. Running validation again starts over.

## Visual selection

After detection, choose a candidate by number or use Previous and Next. The upper strip follows the full line from the first endpoint to the second, compressing or expanding distance along the line. The lower strip samples one source pixel per step around the chosen percentage of the path. Both show a rotated, automatically stretched view of the registered green channel or the monochrome image. Neither strip subtracts stars or reconstructs missing signal. Toggle guides to inspect faint structure. The two strips use independent stretches and cannot be compared photometrically.

Each detection starts pending. Accept, Reject and Pending update just the current row and advance when possible. The pending filter removes completed decisions from the queue. Review and pairs includes weak, insufficient and ambiguous cases. Run full-resolution validation to populate automatic confidence and pair filters. Validation leaves manual decisions intact.

The report follows the selected candidate and retains the overall counts. **Show RGB** reads red and blue on demand for color frames. Each band is stretched separately for inspection. Use **Show G** to return to green. Monochrome data stays monochrome. A failed preview disables acceptance and rejection.

**Save session** writes a new `.at-session` file with detections, validation, decisions, filter, position, guides, color mode and detail position. To resume, choose the registered folder and use **Open session** after the inventory finishes. Detection and validation are skipped. The module compares image names, sizes, modification times, dimensions and channel counts. This check does not compare file contents. Keep the input files unchanged. Sessions contain filenames and diagnostics, with no image pixels. Use a new filename for each save.

**Export CSV** writes all rows including those hidden by filters. The last column, decision, contains keep, reject or pending independently of validation. CSV files cannot restore a session. Save a session before changing folders or leaving PixInsight to resume later.

## Composite

Open the processed image and its matching linear integration as separate main views. Use identical dimensions and pixel scale. The integration must match the registered frames. The processed image may differ by an integer translation of up to 16 pixels per axis and an optional 180° rotation. AstroTrails compares compact peaks across the field and moves only the layer and mask. The reported shift is applied before rotation. Pixels outside the frame are clipped. Weak or ambiguous matches stop the operation. If a single frame fails, the message names it so that you can reject its trails. This check is approximate and can fail in sparse, saturated or starless fields. For other transformations, align a copy in PixInsight first. Rescanning a folder or opening a session clears both view selectors. The integration should have comparable linear levels to the exposures and reject the trails. Verify registration visually. Equal dimensions alone cannot establish alignment. Use the actual stretched pixels for the processed image. A screen transfer function alone does not change pixel values.

Accept only tracks belonging to one target, filter, channel count and exposure group per run. All accepted rows are used, including those outside the current filter. Choose the two views, set opacity and select **Create composite, trails and mask**. The module reads the green or monochrome residual with respect to the integration. A smoothed transverse profile follows supported peaks. Pair flags narrow the search. On paired tracks, the renderer can interpolate across one or two missing profile samples (3 px spacing) if the flanking centers agree within one pixel and their peak ratio is at most 2.5. This interpolation is illustrative, not evidence that the object emitted continuously. This experimental native reconstruction can miss weak or blended signals. Omitted row numbers are reported. No windows are created if all profiles fail.

When the exposures, integration and processed image are all RGB, the layer keeps color. The green channel still sets the path and width. Red, green and blue residuals are measured at each profile sample and their ratios pass through a running median of 21 samples (about 60 px), which rejects noise and crossing stars. Flashes shorter than about 30 px can take the color of the surrounding trail. White balance comes from the integration. The median unsaturated field star is given the linear color of a Sun-like star (R/G 1.06, B/G 0.85). The processed image is not used, so its saturation does not affect the trails. Fields rich in young blue stars or dust can tint the trails slightly. In our M42 test sunlit satellites came out a little yellow. Color ratios are encoded with a 2.2 gamma for sRGB-like working spaces. Fields with fewer than 20 usable stars, and any mono input, produce a grayscale layer. The status line reports the lack of stars.

Brightness follows one asinh curve for every trail, up to full scale. A flash looks brighter than a steady light, but the scale is compressed and is not photometric. Peaks far above or below the typical level are kept when they last at least 60 px, as flashes do, and dropped when shorter, as stars are. Samples saturated in the exposure count as a lower bound of brightness and are left out of the color measurement. Stars that are also bright in the integration are skipped. Reading three channels takes about three times longer than reading one.

The three new 32-bit floating-point windows are an illustrative screen blend, a color or grayscale layer before opacity and an editable soft mask of the full trail footprint. The strongest contribution wins at crossings. The mask is normalized locally and includes interpolation. The composite and the color layer copy the base ICC profile when available. Astrometry and other metadata are not copied. Save the windows separately. Session files store review state only.

## Full-resolution review

Candidate locations come from the detector described below. The second pass reads all three RGB channels or the sole monochrome channel. It samples up to five evenly spaced frames per group and excludes the target exposure from its own reference. At least two other measurements are required at each sample. Groups are processed in batches to limit reference memory. A failed read is reported. If enough other reference frames remain, validation continues.

For every complete 16-pixel slice we sample 41 parallel paths at offsets −20 through +20 pixels. Each mean drops the highest and lowest sample and needs at least 12 finite, nonzero pixels. For each channel we subtract the temporal median of the sky-adjusted reference profiles. The outer flanks (11–20 pixels on each side) give a local baseline and noise scale (1.4826 × MAD, minimum 1e−8). At least 14 flank values and the full inner ±9 pixels must be available. Per-channel contrast is the median of the central three-pixel response (weights 1, 2, 1 divided by four) in these noise units. Color channels can be correlated. The combined response is a heuristic, not a significance test.

The CSV keeps the original eight detection columns first. Per-channel hits count slices with central response ≥2. Unused mono or RGB fields stay blank. Combined measurements require all channels to be usable. The summed normalized profile is divided by the square root of the number of channels. Signal requires a combined central response ≥3. Centering requires a peak above 3 within two pixels of the fitted axis with a neighbor above 1.5. Corroboration requires hits in at least two channels for RGB or the one available channel for mono.

| CSV validation, in order of precedence | Meaning |
|---|---|
| pending | No measurement, for example after cancellation or an error |
| insufficient | Fewer than eight usable slices or fewer than half usable |
| pair | A compatible pair in at least six slices and at least 40% of usable slices |
| moving_pair | Review a consistent peak separation in at least six slices and at least 40% of usable slices, with variable offsets allowed |
| weak | Signal or centering in fewer than 25% of usable slices |
| review | Signal or centering below two thirds, corroboration below half, or intermittent pairs (at least four and 20%) with centering below 80% |
| strong | Signal and centering at least 80%, corroboration at least 75%, and at least 80% of all slices usable |
| supported | Remaining candidates with moderate evidence |

Paired peaks straddle the axis within eight pixels of it, at least four pixels apart. Their midpoint must be within two pixels of the axis. The intervening trough must fall below 70% of the weaker peak. Offset voting allows one pixel of tolerance on either side. For a pair, multiply each signed offset by the unit normal (y2−y1, x1−x2) / length_px and add it to both endpoints to obtain approximate parallel branches. These are review suggestions. A single merged peak does not establish how many objects produced it. A tracking fault may have excellent RGB support. Retain the upstream geometric filters.

Labels are ordinal and experimental. They preserve all input rows. Single-channel emission, intermittent flashes, undersampled or curved tracks and star residuals can change the ranking. The development fields also informed these rules. Test on independent data before interpreting the labels as a measure of reliability.

The additional separation test allows the midpoint to deviate up to four pixels from the axis. Peaks must have a trough in the combined profile and show a trough below 80% of the lower peak in two channels (one for mono), with both peaks above two local noise units in each of those channels. Each slice votes once per compatible separation within one pixel. The CSV includes the strongest vote count and spacing in pixels. A spacing without sustained support is diagnostic only. This test never fabricates separate endpoints or establishes physical motion.

### Replaying extracted profiles

The optional test executable `profiles MANIFEST` calls the same evidence calculation as the module. Each manifest line contains a candidate ID, a target strip file and two to five reference strip files, separated by whitespace. Exclude the target exposure from the references. Each strip line contains the ID, zero-based channel, and flattened samples in units of 1e−8 or `nan`. Supply complete sets of 41 values per slice and one or three channels. Replay exercises the classifier independently of detection and file loading. Do not mix historical controls with live candidate counts.

## Method and limitations

- Frames are sorted by DATE-OBS and filename. A background reference uses the median of five evenly spaced frames, or three for small groups. Only the green channel of RGB images or the single monochrome channel is used. Values are summed over complete 3 × 3 cells.
- Subtract each frame's sampled median and the reference. Remove a local background estimated from four samples 15 pixels away. A robust noise estimate uses 1.4826 times the median absolute deviation. Seed cells must exceed 2.65 times this scale above the median with two neighbors above 1.5 times the scale. Bright reference structures and uncovered samples are suppressed.
- A Hough search uses 900 orientations and 6-pixel distance bins. Iterative orthogonal fits select supported straight runs of at least 300 pixels. Near-axis lines close to image boundaries are filtered to limit registration artifacts. Long gaps, close parallel trails, curved or faint tracks and genuine edge-parallel trails can be missed. For busy frames the search uses up to 30,000 strongest points and tests at most 140 peaks.
- A fit reusing at least 60% of its support from stronger detections is suppressed. Near-identical segments recurring in at least four distinct frames of the same group are excluded as possible registration boundaries. This may also suppress repeated physical tracks on the same path. The endpoint tolerance is 40 pixels along the track and 10 pixels across it, with an angular tolerance of about 0.46 degrees.
- In groups of at least eight exposures, a bit mask records occupied cells from up to 32 evenly spaced frames. A fit is removed if four sampled frames each show support in at least 60% of its 24-pixel intervals within a narrow band. Dense fields and recurring tracks can cause genuine signal loss.
- The detector searches transverse profiles in 24-pixel slices around each seed. Separate straight fits require two sustained ridges and a valley in at least four shared slices. Short overlaps are checked with both assignments of the outer tails. A supported extension can overlap another branch. This does not establish that there are three distinct objects. Broad unresolved profiles can stay merged. Fits that switch between off-axis peaks can be rejected.
- Collinear fragments with a gap up to 420 pixels and at most 46% of their combined length can be joined if both stay within 3 pixels of the chord and coverage remains at least 60%. The endpoints span the gap. A joined segment does not imply continuous illumination.
- Eight or more widely distributed parallel lines with similar lengths can indicate tracking loss. The summary lists affected frames. Only the suspect cluster is excluded, so check these exposures for genuine parallel passes. This is a geometric heuristic, not a measurement from guide logs.
- A detection is a line candidate in one exposure. A physical pass may produce several segments. The module does not identify objects or infer motion direction.

For group regression tests use `sparse WIDTH HEIGHT --group FILE...` with a single ordered exposure group. Supply the same 3 × 3 cell coordinates used by the detector. This exercises the line and group filters from the native module. The input files contain measurements, not reference labels. There is no dependency on particular target names, sky coordinates or exposure times.

## Development checks

With matching Apple Silicon PCL archives in the directory configured by PCL_LIB_DIR, configure CMake with PCL_ROOT set to the PixInsight installation and enable BUILD_TESTING. Build and run CTest. The sparse test driver consumes width, height and one or more JSON files of flattened integer triples (x, y, quantized signal). It tests the line search independently of the image reader. The synthetic sequence test exercises the complete detector with a memory-backed reader. Signed binaries, personal keys and observation data are excluded from the published source.
