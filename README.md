# PCSC Signal Processing

![cover](docs/cover.png)

*Contours drawn by the program: chest CT, Lake Geneva, cell nuclei.*

A command-line program that filters images (PGM) and sounds (WAV) in the
Fourier domain and analyses them. What it does (input, filters, analyses,
plots, output) is described in a TOML configuration file: changing the
behaviour never requires recompiling.

## 1. Requirements

To install: a C++20 compiler (GCC 11+ or Clang 16+), CMake 3.20+, Git, Boost
(iostreams and filesystem, used by gnuplot-iostream), gnuplot with the
`pngcairo` terminal, and optionally Doxygen and Graphviz for the documentation.

```bash
# macOS
xcode-select --install
brew install cmake boost gnuplot doxygen graphviz

# Ubuntu / Debian
sudo apt update
sudo apt install build-essential cmake git gnuplot doxygen graphviz \
                 libboost-iostreams-dev libboost-filesystem-dev
```

CMake downloads the other libraries at a fixed version during the first
configuration: [dr_libs](https://github.com/mackron/dr_libs) (WAV files),
[toml++](https://github.com/marzer/tomlplusplus) (configuration),
[gnuplot-iostream](https://github.com/dstahlke/gnuplot-iostream) and
[GoogleTest](https://github.com/google/googletest). A missing Boost stops the
configuration with the command to install it; a missing gnuplot only gives a
warning, but then every analysis that draws a plot fails.

Tested with Apple Clang 21.0 (macOS 26.6), GCC 13 (Linux) and GCC 15.2 with
CMake 4.2 (Ubuntu 26.04).

## 2. Compile, test and document

From the project root:

```bash
git clone https://github.com/andremunno/pcsc-signal-processing.git
cd pcsc-signal-processing
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure   # 115 tests
doxygen Doxyfile                             # docs/html/index.html
```

This builds the program `build/src/signal_processing` and the tests
`build/tests/unit_tests`. Release mode is recommended: the FFTs of the images
are several times faster than in Debug. The four examples are among the tests
only if gnuplot was found.

## 3. Usage and program flow

```bash
./build/src/signal_processing examples/smooth_nuclei.toml
```

The only argument is the configuration file; its paths are relative to the
directory the program is run from (the project root for the examples). On any
error the program prints a message on `stderr` and exits with code 1.

### Program flow

1. `main` reads the path of the configuration file.
2. `ReadConfig` parses the TOML file into plain structures and checks every
   value.
3. `Run` chooses the file format from the extension (`PgmFormat` gives an
   `Image`, `WavFormat` a `Sound`): the only choice of a type at run time,
   everything after is a template.
4. The factory builds every part before the samples are read, so that a wrong
   configuration is reported at once (only the PGM header is read, for
   `max_value = "auto"`).
5. `Pipeline::Process` reads the input, runs the `input` analyses, applies the
   filters in order, runs the `output` analyses and writes the result, channel
   by channel.

### Configuration file

Every key, with its default:

```toml
input  = "examples/data/nuclei_b.pgm"  # .pgm (image) or .wav (sound)
output = "out/nuclei_smooth.pgm"       # same extension as the input
policy = "clamp"       # out-of-range values: cut ("clamp") or stretch ("rescale")
max_value = 255        # white level of an output PGM, or "auto" (as the input)

[[filters]]            # any number, applied in this order
type = "lowpass"       # or "highpass"; ideal mask on the radial frequency
cutoff = 0.2           # cycles per sample, at most 0.5 (Hz = cutoff x sample rate)

[[analyses]]           # any number
type = "contour"       # or "histogram" (then bins = 64 is required); contours: images only
level = "auto"         # a number, or "auto" for Otsu's method
stage = "output"       # before ("input") or after ("output") the filters
background = "input"   # image under the contours (default "analysed")
title = "Nuclei"       # default "Histogram of the output", ...
plot = "out/nuclei_contours.png"  # or "show" for a gnuplot window; none: no plot
```

Pixel values are read between 0 (black) and 1 (white), so a level of 0.5 is
half gray at any bit depth.

### Examples

Each example writes its results in `out/<name of the example>/`:

| Configuration | What it shows |
|---|---|
| `smooth_nuclei.toml` | Cell nuclei (696 x 520): a low-pass removes their texture, then the contours at Otsu's level; the same contours without the filter are ragged |
| `contours_ct.toml` | Chest CT (512 x 512): after a strong low-pass, the contours follow the lungs, the bronchi and the body |
| `contours_lake.toml` | Lake Geneva from a satellite (768 x 512, water bright): the contour is the shoreline |
| `secret_message.toml` | Stereo sound: a voice covered by a buzz below 300 Hz and a hiss above 3.6 kHz; a high-pass and a low-pass keep the voice (listen to `secret_revealed.wav`) |

## 4. Code structure

![class diagram](docs/design/class_diagram.jpg)

The source of the diagram is `docs/design/design.puml`; the image was drawn by
ChatGPT from it, to be easier to read, and checked against the code.

| Directory | Content |
|---|---|
| `src/data` | `Data<T, N>` (N-dimensional array, row major), `Signal`, `Image`, `Sound`, `Spectrum`; concepts `Scalar` and `SignalType` |
| `src/io` | `Reader` and `Writer` interfaces; PGM and WAV implementations |
| `src/processing` | FFT; `Filter`, `FourierFilter`; `Mask`, `CutoffMask`, `LowPassMask`, `HighPassMask` |
| `src/analysis` | `Analysis`, `HistogramAnalysis`, `ContourAnalysis`; `Plot`, `Series`; `Output`, `GnuplotOutput` |
| `src/orchestration` | `ReadConfig`, factory, `Pipeline`, `Run` |

### Design choices

- **Template Method**: `Filter::Apply` and `Analysis::Analyze` loop over the
  channels in the base class and call the virtual `ApplyToChannel` /
  `ComputeChannel` of each subclass.
- **Strategy**: a `FourierFilter` owns a `Mask`; a new filter shape is one new
  class with a `Gain`.
- **File formats as traits**: `PgmFormat` and `WavFormat` hold the extension,
  the signal type, and how to build the reader and the writer (concept
  `FileFormat`). `Run` tries a list of formats; a new format is one struct and
  one name in that list.
- **Templates** on the sample type and the dimension: the same code handles
  sounds and images. Concepts reject wrong types at compile time.
- **Conventions**: [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html),
  checked with `clang-format`; deviations: `.cpp` instead of `.cc`, and
  exceptions for invalid input.
- **Ownership and memory**: no raw `new`/`delete`. `RunPipeline` builds the
  `Pipeline` on the stack, so every part is freed when it returns:

| Object | Owned by | Lives | Used by others through |
|---|---|---|---|
| reader, writer, filters, analyses, outputs | `Pipeline` (`std::unique_ptr`) | the whole run | the abstract base class |
| `Mask` | its `FourierFilter` (`std::unique_ptr`) | as long as the filter | `Gain` |
| signal | local of `Pipeline::Process` | one `Process` call | filters: reference, changed in place; analyses: `const&` and `std::span` |
| copy of the input | `std::optional` in `Process` | only if an output analysis draws on it | `const&` |
| `Spectrum` of a channel | `FourierFilter::ApplyToChannel` | one channel | moved into the inverse FFT, not copied |
| dr_wav sample buffer | `std::unique_ptr` with a `drwav_free` deleter | until copied into `Data` | none |

## 5. Features and tests

- **Files**: PGM (P2 and P5, 8 or 16 bit); WAV with any number of channels,
  read in any PCM format, written in 16-bit PCM.
- **FFT** of any length (radix 2, direct DFT on the odd part), in any number of
  dimensions.
- **Filters**: ideal low-pass and high-pass, chained in any order.
- **Analyses**, before or after the filters: histograms; contour lines by
  marching squares at a fixed level or at Otsu's level, on the filtered or the
  original image. Plots as PNG files or gnuplot windows, one panel per channel.

| Test file | What it checks | Tests |
|---|---|---|
| `data_test` | shape, row-major order, strides, lines along every axis | 9 |
| `signal_test` | checks of the constructors | 5 |
| `fft_test` | known spectra, agreement with the DFT definition (any size, 2D), round trips up to 3D | 9 |
| `spectrum_test` | bin and radial frequencies, magnitude, phase, symmetry | 8 |
| `mask_test` | gains around the cutoff; invalid cutoffs | 5 |
| `fourier_filter_test` | signals with known spectra (sounds, stereo, image) | 5 |
| `histogram_test` | bins, counts, fractions, edge cases | 9 |
| `contour_test` | all 16 cases, interpolation, saddles, closed contour, Otsu | 14 |
| `io_test` | PGM and WAV round trips (8 to 32 bit), policies, invalid files | 12 |
| `config_test` | a complete file, the defaults, 11 invalid files | 16 |
| `factory_test`, `pipeline_test`, `run_test` | the options reach the parts; the pipeline with fake parts; file to file | 17 |
| `tests/CMakeLists.txt` | the program: usage message, missing file, the four examples | 6 |

To check the tests themselves, bugs were introduced on purpose in the masks,
the FFT and the contours: each one made several tests fail.

## 6. TODOs and perspectives

### Limitations

- **Ringing (Gibbs)**: the masks are ideal (gain 0 or 1), so sharp edges show
  ripples after filtering. They are also isotropic (no direction).
- **Slow for sizes that are not powers of 2**: the nuclei image (696 x 520)
  takes about 7 s, the CT (512 x 512) 1.4 s, in Release.
- **Otsu** works on a 256-bin histogram spanning the range of the image: an
  approximation, even for 8-bit inputs.
- **Contours**: one level per analysis; the segments are not joined into
  curves.
- **Configuration**: unknown keys are ignored; analyses run only before or
  after all the filters; the cutoff of a sound is not given in Hz.
- **Output**: WAV always 16-bit; a failure of gnuplot in window mode is not
  detected; macOS Preview does not open 16-bit PGM files.
- **`Data` indices**: `data({i})` on a 2D array compiles and means
  `data({i, 0})`.

### Possible extensions

- Smooth (Gaussian, Butterworth), band-pass and directional masks.
- A `cutoff_hz` key, and an error for unknown keys.
- Thresholding and morphology; several contour levels (k-means), joined into
  polygons.
- Other formats, each a `Reader`/`Writer` pair and a format struct: PPM
  (color), PNG, FLAC, MP3; and 3D or 4D signals such as fMRI, since `Data<T, N>` and the FFT already
  work in any dimension.
## 7. Credits, AI use and authors

**Data.**
- Nuclei: image set BBBC039v1 (Caicedo et al. 2018) from the
  [Broad Bioimage Benchmark Collection](https://bbbc.broadinstitute.org/BBBC039)
  [Ljosa et al., Nature Methods, 2012], [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/);
  one image, converted to 8-bit PGM with a contrast stretch.
- Chest CT: "CT image of breast implants" by
  [Jmarchn](https://commons.wikimedia.org/wiki/User:Jmarchn) (2023),
  [Wikimedia Commons](https://commons.wikimedia.org/wiki/File:CT_image_of_breast_implants.jpg),
  [CC BY-SA 3.0](https://creativecommons.org/licenses/by-sa/3.0/); converted to
  grayscale, cropped and resized to 512 x 512. This image and the images derived
  from it (its contour plots and the left panel of `docs/cover.png`) are under
  the same license.
- Lake Geneva: "Lake Geneva by Sentinel-2", Copernicus Sentinel-2, ESA,
  [Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Lake_Geneva_by_Sentinel-2.jpg);
  contains modified Copernicus Sentinel data 2018. Resized to 768 x 512 and
  turned into one channel (blue minus red).

**AI assistance.** Parts of the code, the tests and the documentation were
written with the help of an LLM (Claude). The image of the class diagram was
drawn with ChatGPT from our PlantUML source. Both authors reviewed and can
explain all of the code.

**Authors.** Andrea Munno, Georges Sakr.
