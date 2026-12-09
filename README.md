# PCSC Signal Processing

![cover](docs/cover.png)

*Contours drawn by the program: chest CT, Lake Geneva, cell nuclei.*

A command-line program that filters images (PGM) and sounds (WAV) in the
Fourier domain and analyses them. What it does
(input, filters, analyses, plots, output) is described in a TOML configuration
file: changing the behaviour never requires recompiling.

## Contents

1. Requirements
2. Compile, test and document
3. Usage and program flow
4. Code structure
5. Features and tests
6. TODOs and perspectives
7. Credits, AI use and authors

## 1. Requirements

The program is built with CMake. A few tools and one library must be installed
on the system; the other libraries are downloaded by CMake during the first
configuration (an internet connection is needed for that step only).

### Dependencies to install

| Dependency | Needed for | macOS (Homebrew) | Ubuntu / Debian | Windows (MSYS2, UCRT64) |
|---|---|---|---|---|
| C++20 compiler (GCC 11 or newer, Clang 16 or newer) | building | `xcode-select --install` | `build-essential` | `mingw-w64-ucrt-x86_64-gcc` |
| CMake 3.20 or newer | building | `cmake` | `cmake` | `mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja` |
| Git | downloading the libraries below | included in the Xcode tools | `git` | `git` |
| Boost (iostreams, filesystem) | gnuplot-iostream, which sends the plots to gnuplot | `boost` | `libboost-iostreams-dev libboost-filesystem-dev` | `mingw-w64-ucrt-x86_64-boost` |
| gnuplot, with the `pngcairo` terminal | drawing the plots of the analyses | `gnuplot` | `gnuplot` | `mingw-w64-ucrt-x86_64-gnuplot` |
| Doxygen and Graphviz (optional) | building the documentation | `doxygen graphviz` | `doxygen graphviz` | `mingw-w64-ucrt-x86_64-doxygen mingw-w64-ucrt-x86_64-graphviz` |

Everything at once:

```bash
# macOS
xcode-select --install
brew install cmake boost gnuplot doxygen graphviz

# Ubuntu / Debian
sudo apt install build-essential cmake git gnuplot doxygen graphviz \
                 libboost-iostreams-dev libboost-filesystem-dev

# Windows: install MSYS2 (https://www.msys2.org), open the "MSYS2 UCRT64"
# terminal and run
pacman -S git mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,boost,gnuplot,doxygen,graphviz}
```

On Windows, all the commands of this README are run in that MSYS2 UCRT64
terminal, which works like the Linux one. The Windows instructions have not
been tested yet.

The configuration checks the two that are easy to forget: a missing Boost stops
it with the command to install it, and a missing gnuplot gives a warning (the
program still builds and runs, but every analysis that draws a plot fails).

Tested with Apple Clang 21.0 on macOS 26.6 (Apple silicon).

### Dependencies fetched by CMake

These libraries are declared with `FetchContent` in `CMakeLists.txt`, at a fixed
version, and downloaded into the build directory (`_deps/`): nothing to install.

| Library | Version | Used for | License |
|---|---|---|---|
| [dr_libs](https://github.com/mackron/dr_libs) (`dr_wav.h`) | commit `e381981` | reading and writing WAV files | Public domain or MIT-0 |
| [toml++](https://github.com/marzer/tomlplusplus) | v3.4.0 | reading the configuration file | MIT |
| [gnuplot-iostream](https://github.com/dstahlke/gnuplot-iostream) | commit `82b6f0b` | sending commands and data to gnuplot | MIT |
| [GoogleTest](https://github.com/google/googletest) | v1.17.0 | unit tests | BSD 3-Clause |

## 2. Compile, test and document

All commands are run from the project root.

### Compile

```bash
git clone https://github.com/andremunno/pcsc-signal-processing.git
cd pcsc-signal-processing
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

This gives the program `build/src/signal_processing` and the test executable
`build/tests/unit_tests`. Release mode is recommended: the FFTs of the image
examples are several times faster than in Debug mode.

### Run the tests

```bash
ctest --test-dir build --output-on-failure
```

This runs the 114 tests: the unit tests, two runs of the program with wrong
arguments, and the four examples of section 3 (these need gnuplot and are
not registered without it).

### Build the documentation

```bash
doxygen Doxyfile
open docs/html/index.html        # xdg-open on Linux, start on Windows (MSYS2)
```

The main page is this README. The formulas are drawn by MathJax, which is
loaded from the internet.

## 3. Usage and program flow

### Running the program

```bash
./build/src/signal_processing examples/smooth_nuclei.toml
```

The only argument is the configuration file. Its paths are relative to the
directory the program is run from (the examples expect the project root); the
directories of the output files are created. On any error the program prints
a message on `stderr` and exits with code 1.

### Program flow

1. `main` reads the path of the configuration file.
2. `ReadConfig` parses the TOML file into plain structures (`Config`,
   `FilterSpec`, `AnalysisSpec`) and checks every value.
3. `Run` chooses the signal type from the extension: `.pgm` gives an
   `Image` (2D), `.wav` a `Sound` (1D). It is the only run-time choice of a
   type; from here on everything is a template instantiated for that type.
4. The factory builds every part (reader, writer, filters, analyses and their
   outputs) **before reading the samples** (only the PGM header is read, when
   `max_value` is `auto`), so that a wrong configuration is reported at once.
5. `Pipeline::Process` reads the input, runs the `input` analyses, applies the
   filters in the order of the file, runs the `output` analyses and writes the
   result. Each channel (for instance each side of a stereo sound) is
   processed on its own.

### Configuration file (TOML)

| Key | Values | Default | Meaning |
|---|---|---|---|
| `input` | path of a `.pgm` or `.wav` file | required | signal to process |
| `output` | path with the same extension | required | result |
| `policy` | `"clamp"` or `"rescale"` | `"clamp"` | values out of range when writing: cut them, or stretch all the values to the full range |
| `max_value` | integer from 1, or `"auto"` | `255` | white level of an output PGM (2 bytes per pixel from 256); `"auto"` keeps the one of the input |
| **`[[filters]]`** | | | one table per filter, applied in order |
| `type` | `"lowpass"` or `"highpass"` | required | ideal mask on the radial frequency |
| `cutoff` | number > 0, in cycles per sample (at most 0.5) | required | for a sound, in Hz: cutoff x sample rate |
| **`[[analyses]]`** | | | one table per analysis |
| `type` | `"histogram"` or `"contour"` | required | contours only for images |
| `bins` | positive integer | required for `histogram` | number of bins |
| `level` | number, or `"auto"` | required for `contour` | contour level; `"auto"` chooses it with Otsu's method |
| `stage` | `"input"` or `"output"` | `"output"` | before or after the filters |
| `background` | `"analysed"` or `"input"` | `"analysed"` | image under the contour lines; `"input"` uses the original image even at the output stage |
| `title` | text | "Histogram of the output", ... | title of the plot |
| `plot` | PNG path, or `"show"` | no plot | file to write, or a gnuplot window |

Pixel values are read between 0 (black) and 1 (white), so a contour level of
0.5 means half gray whatever the bit depth.

### Examples

```bash
for example in smooth_nuclei contours_ct contours_lake secret_message; do
  ./build/src/signal_processing examples/$example.toml
done
```

Every example writes its results in `out/<name of the example>/`.

#### Smooth an image and outline the nuclei (`smooth_nuclei.toml`)

Fluorescence image of cell nuclei (696 x 520). A low-pass filter (cutoff 0.2)
removes the grainy texture inside the nuclei, then the contours are drawn at
Otsu's level, on the original image. The same contours on the unfiltered
image, for comparison, are ragged and also appear inside the nuclei.
Results: `nuclei_smooth.pgm`, `nuclei_contours.png`,
`nuclei_contours_input.png`.

#### Contours of a chest CT (`contours_ct.toml`)

Axial slice of a chest CT (512 x 512). After a strong low-pass (0.045), Otsu's
level separates air from tissue: the contours follow the lungs, the main
bronchi and the outline of the body. Results: `ct_smooth.pgm`,
`contours.png`, `histogram.png` (of the filtered image).

#### Shoreline of Lake Geneva (`contours_lake.toml`)

Satellite image turned into a "water" channel (blue minus red, 768 x 512), so
that the lake is bright and the land dark. The low-pass (0.025) removes the
texture of the fields and Otsu's level draws the shoreline. Results:
`lake_smooth.pgm`, `contours.png`, `histogram_input.png`.

#### Hidden message in a stereo sound (`secret_message.toml`)

A stereo sound (16 kHz, 8 s) where a spoken message is covered by a low buzz
(below 300 Hz) and a hiss (3.6 to 7.9 kHz), both about 35 dB louder than the
voice. A high-pass at 300 Hz (0.01875) and a low-pass at 3.4 kHz (0.2125)
keep only the band of the voice. Listen to `secret_revealed.wav`; the
histograms `secret_hist_input.png` and `secret_hist_output.png` show the
amplitudes before and after.

## 4. Code structure

### Class diagram

![class diagram](docs/design/class_diagram.jpg)

The image is `docs/design/class_diagram.jpg`; its PlantUML source is
`docs/design/design.puml`. To make it easier to read, the image was drawn with
ChatGPT from the PlantUML source, which it reproduces faithfully: same classes,
members and relations (we checked it against the code).

### Modules

| Directory | Content |
|---|---|
| `src/data` | `Data<T, N>` (N-dimensional array, row major), `Signal` with its two types `Image` (2D) and `Sound` (1D), `Spectrum` (complex coefficients and their frequencies); concepts `Scalar` and `SignalType` |
| `src/io` | `Reader` and `Writer` interfaces; PGM and WAV implementations |
| `src/processing` | FFT; `Filter` and `FourierFilter`; `Mask`, `CutoffMask`, `LowPassMask`, `HighPassMask` |
| `src/analysis` | `Analysis`, `HistogramAnalysis`, `ContourAnalysis`; `Plot`, `Series`; `Output` and `GnuplotOutput` |
| `src/orchestration` | `ReadConfig`, factory, `Pipeline`, `Run` |
| `src/main.cpp` | the executable |

### Design choices

- **Template Method**: `Filter::Apply` and `Analysis::Analyze` loop over the
  channels once, in the base class, and call the protected virtual
  `ApplyToChannel` / `ComputeChannel` that each subclass defines.
- **Strategy**: a `FourierFilter` owns a `Mask`; a new filter shape is one new
  class with a `Gain`.
- **Templates on the sample type and the dimension**: the same code handles
  sounds and images (the FFT works along every axis of a `Data<T, N>`).
  Concepts (`Scalar`, `SignalType`) reject wrong types at compile time.
- **Fail fast**: every part is built from the configuration before the
  samples are read.
- **Ownership and memory**: the pipeline owns its parts through
  `std::unique_ptr`. The signal exists once: the filters change it in place,
  the analyses read it through references and spans, and a copy of the input
  is kept only when an analysis asks for it as background.
- **Conventions**: [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html),
  formatted with `clang-format` (`.clang-format` at the root). Two deviations:
  `.cpp` files instead of `.cc`, and exceptions for invalid input and files.

## 5. Features and tests

### Features

- **Files**: PGM images, ASCII (P2) or binary (P5), 8 or 16 bits per pixel;
  WAV sounds with any number of channels, read in any PCM format and written
  in 16-bit PCM with the same sample rate. Output values are clamped or
  rescaled.
- **FFT** of any length (radix-2 Cooley-Tukey, direct DFT on the odd part) in
  any number of dimensions.
- **Filters**: ideal low-pass and high-pass on the radial frequency, chained in
  any order.
- **Analyses**, before or after the filters: histogram with any number of
  bins; contour lines by marching squares (linear interpolation, saddle cells
  resolved by the cell center), at a fixed level or at Otsu's level, drawn on
  the filtered or on the original image.
- **Plots**: PNG files or gnuplot windows, one panel per channel.

### Tests

The tests use GoogleTest; `ctest` runs them all (see section 2).

| Test file | What it checks | Tests |
|---|---|---|
| `data_test` | shape, row-major order, strides, lines along every axis (1D to 3D) | 9 |
| `signal_test` | checks of the constructors (no channel, different shapes, sample rate) | 5 |
| `fft_test` | impulse, constant and cosine spectra; agreement with the definition of the DFT (powers of 2, mixed and prime sizes, 2D); round trips up to 3D | 9 |
| `spectrum_test` | bin frequencies (even and odd lengths), radial frequency, magnitude, phase, scaling, Hermitian symmetry | 8 |
| `mask_test` | gains below, at and above the cutoff; invalid cutoffs (including NaN and infinity) | 5 |
| `fourier_filter_test` | signals with known spectra: low-pass, high-pass, stereo, a checkerboard image | 5 |
| `histogram_test` | bins, counts and fractions; edge cases | 9 |
| `contour_test` | the 16 cases, interpolation, both saddle cases, a closed contour, Otsu's level, the plots | 14 |
| `io_test` | PGM (8 and 16 bit, P2) and WAV (stereo, 24 and 32 bit) round trips, policies, invalid files | 12 |
| `config_test` | a complete file, the defaults, 11 invalid files | 16 |
| `factory_test` | the options reach the parts that are built | 6 |
| `pipeline_test` | `Pipeline::Process` with fake reader, writer, analyses and output | 3 |
| `run_test` | from file to file (image and stereo sound); errors before reading | 7 |
| `tests/CMakeLists.txt` | the program itself: usage message, missing file, the four examples | 6 |

To check that the tests detect errors, bugs were introduced on purpose in the
masks, the FFT and the contours: each one made several tests fail.

## 6. TODOs and perspectives

### Limitations and known problems

- **Ringing (Gibbs).** The masks are ideal (gain 0 or 1): next to sharp
  edges, the filtered image shows ripples.
- **Slow for sizes that are not powers of 2.** The FFT splits by 2 only, then
  computes a direct DFT on the odd part. The 696 x 520 nuclei image takes
  about 7 s, the 512 x 512 CT about 1.4 s (Release).
- **Cutoff in cycles per sample**, not in Hz: for a sound, the frequency in Hz
  is the cutoff times the sample rate.
- **Masks are isotropic**: the gain depends only on the radial frequency, so a
  filter cannot act on one direction only.
- **Automatic contour level (Otsu) on a 256-bin histogram.** The level can only
  fall on a bin edge, and the class means use the bin centers, so its
  resolution is 1/256 of the range of the values. The bins span the range of
  the image, not its gray levels, so the result is an approximation even for
  8-bit inputs (it can differ from exact Otsu when two splits are close); the
  number of bins is not configurable.
- **Contours**: one level per analysis, and the segments are not joined into
  closed curves.
- **Configuration**: unknown keys are ignored (a misspelled optional key falls
  back to its default), and analyses run only before or after all the filters.
- **Output**: WAV files are always written in 16-bit PCM. In window mode
  (`plot = "show"`), a failure of gnuplot is not detected.
- **`Data` indices**: `data({i})` on a 2D array compiles and means
  `data({i, 0})`, because a `std::array` fills the missing values with zeros.
- macOS Preview does not display 16-bit PGM files (other viewers do).

### Possible extensions

- Smooth masks (Gaussian, Butterworth) against the ringing; band-pass masks;
  directional masks, with a gain of the two frequencies of each axis.
- A `cutoff_hz` key for sounds (the sample rate is already read).
- A threshold filter (binary image) and morphological operations.
- Several contour levels, for instance chosen by k-means on the intensities;
  segments joined into polygons.
- An error for unknown keys of the configuration.
- Other file formats, as new `Reader` and `Writer` subclasses: color images
  (PPM, whose three channels an `Image` can already hold), PNG or TIFF through
  a library, and other audio formats (FLAC and MP3, with dr_flac and dr_mp3
  from the same dr_libs as dr_wav). WAV files with any number of channels are
  already supported.
- Volumes and time series, such as fMRI (a 3D image of the brain every few
  seconds). `Data<T, N>` and the FFT already work in any number of dimensions;
  this would need a 3D or 4D signal type, a reader for the NIfTI format and 3D
  contours (marching cubes). Filtering space and time separately would also
  need a cutoff per axis, since the radial frequency mixes the two. A typical
  run (64 x 64 x 40 voxels, 200 times) has 33 million values: about 260 MB in
  `double`, and twice that for its complex spectrum.
- At compile time: a traits class per file format instead of the
  `if constexpr (N == 2)` of the factory, and `Data` indices given as
  `data(i, j)` and checked with `sizeof...(I) == N`.

## 7. Credits, AI use and authors

### Data sources

- Nuclei (`examples/data/nuclei_b.pgm`): image set BBBC039v1
  (Caicedo et al. 2018), available from the
  [Broad Bioimage Benchmark Collection](https://bbbc.broadinstitute.org/BBBC039)
  [Ljosa et al., Nature Methods, 2012], released under
  [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/).
  Changes: one of the 200 images, converted from 16-bit TIFF to 8-bit PGM
  with a contrast stretch.

- Chest CT (`examples/data/ct_chest.pgm`): "CT image of breast implants",
  by [Jmarchn](https://commons.wikimedia.org/wiki/User:Jmarchn) (2023), from
  [Wikimedia Commons](https://commons.wikimedia.org/wiki/File:CT_image_of_breast_implants.jpg),
  licensed under
  [CC BY-SA 3.0](https://creativecommons.org/licenses/by-sa/3.0/).
  Changes: converted to grayscale, cropped to a square, resized to
  512 x 512 pixels and saved as PGM. This image, and the images derived
  from it (its contour plots, and the left panel of `docs/cover.png`), are
  distributed under the same
  license, CC BY-SA 3.0. The rest of the repository keeps its own license.

- Lake Geneva (`examples/data/lake_geneva.pgm`): "Lake Geneva by Sentinel-2",
  Copernicus Sentinel-2, ESA, from
  [Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Lake_Geneva_by_Sentinel-2.jpg).
  Contains modified Copernicus Sentinel data 2018.
  Changes: resized to 768 x 512 pixels and converted to one channel
  (blue minus red, so that water is bright and land is dark). Its contour
  plot is the middle panel of `docs/cover.png`.

### Use of AI assistance

Parts of the code, the tests and the documentation were written with the help
of an LLM (Claude). The image of the class diagram was drawn with ChatGPT from
our PlantUML source (see section 4). Both authors reviewed and can explain all
of the code.

### Authors

- Andrea Munno
- Georges Sakr
