# PCSC Signal Processing

![cover](docs/cover.png)

<!-- One or two sentences: what the program does -->

## Table of contents

<!-- Links to the sections below -->

## 1. Requirements

The program is built with CMake. A few tools and one library must be installed
on the system; the other libraries are downloaded by CMake during the first
configuration (an internet connection is needed for that step only).

### Dependencies to install

| Dependency | Needed for | macOS (Homebrew) | Ubuntu / Debian |
|---|---|---|---|
| C++20 compiler (GCC 11 or newer, Clang 16 or newer) | building | `xcode-select --install` | `build-essential` |
| CMake 3.20 or newer | building | `cmake` | `cmake` |
| Git | downloading the libraries below | included in the Xcode tools | `git` |
| Boost (iostreams, filesystem) | gnuplot-iostream, which sends the plots to gnuplot | `boost` | `libboost-iostreams-dev libboost-filesystem-dev` |
| gnuplot, with the `pngcairo` terminal | drawing the plots of the analyses | `gnuplot` | `gnuplot` |
| Doxygen and Graphviz (optional) | building the documentation | `doxygen graphviz` | `doxygen graphviz` |

Everything at once:

```bash
# macOS
xcode-select --install
brew install cmake boost gnuplot doxygen graphviz

# Ubuntu / Debian
sudo apt install build-essential cmake git gnuplot doxygen graphviz \
                 libboost-iostreams-dev libboost-filesystem-dev
```

The configuration checks the two that are easy to forget: a missing Boost stops
it with the command to install it, and a missing gnuplot gives a warning (the
program still builds and runs, but every analysis that draws a plot fails).

Tested with Apple Clang 21.0 on macOS 26.6 (Apple silicon)

### Dependencies fetched by CMake

These libraries are declared with `FetchContent` in `CMakeLists.txt`, at a fixed
version, and downloaded into the build directory (`_deps/`): nothing to install.

| Library | Version | Used for | License |
|---|---|---|---|
| [dr_libs](https://github.com/mackron/dr_libs) (`dr_wav.h`) | commit `e381981` | reading and writing WAV files | Public domain or MIT-0 |
| [toml++](https://github.com/marzer/tomlplusplus) | v3.4.0 | reading the configuration file | MIT |
| [gnuplot-iostream](https://github.com/dstahlke/gnuplot-iostream) | commit `82b6f0b` | sending commands and data to gnuplot | MIT |
| [GoogleTest](https://github.com/google/googletest) | v1.17.0 | unit tests | BSD 3-Clause |

## 2. Build

### Configure and compile

<!-- Exact commands; recommend -DCMAKE_BUILD_TYPE=Release -->

### Build the documentation

<!-- Doxygen target -->

### Run the tests

<!-- ctest -->

## 3. Usage

### Running the program

<!-- ./build/src/signal_processing <config.toml>, run from the project root -->

### Configuration file (TOML)

#### General options

<!-- input, output, policy, max_value -->

#### Filters

<!-- [[filters]]: type, cutoff -->

#### Analyses

<!-- [[analyses]]: type, bins, level, stage, title, plot -->

### Examples

#### Smooth an image and outline the nuclei

#### Outline the lungs on a chest X-ray

#### Hidden message (stereo sound)

### Outputs

<!-- Convention: every example writes its results in out/<name of the TOML>/ -->

## 4. Program flow

<!-- main -> ReadConfig -> Run -> factory -> Pipeline::Process
     (read, input analyses, filters, output analyses, write) -->

## 5. Code structure

### Class diagram

<!-- UML v9 from docs/design/ -->

### Modules

#### data

#### io

#### processing

#### analysis

#### orchestration

### Design choices

<!-- Template Method (Filter, Analysis), Strategy (Mask), concepts,
     unique_ptr ownership, configuration file instead of recompiling -->

## 6. Tests

### What is tested

### How to run them

## 7. Limitations and known problems

<!-- Gibbs ringing, slow DFT for sizes not powers of 2, spectral leakage,
     PGM and WAV only, two analysis stages only, contours as segments,
     touching nuclei, silent gnuplot in window mode, 16-bit PGM in Preview -->

## 8. Possible extensions

<!-- VtkOutput, linked polygons, watershed, GaussianMask, ThresholdFilter -->

## 9. Data sources and credits

<!-- BBBC039 nuclei, Montgomery County X-ray Set (Jaeger et al. 2014),
     voice recorded by Georges -->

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

## 10. Use of AI assistance

<!-- Declaration of LLM use, consistent with the commit messages -->

## Authors

- Andrea Munno
- Georges Sakr
