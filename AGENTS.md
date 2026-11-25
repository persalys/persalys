# AGENTS.md

This file provides guidance to AI agents such as OpenCode when working with code in this repository.

## What is Persalys ?

Persalys is an open-source graphical user interface dedicated to uncertainty quantification (UQ) based on OpenTURNS.
It consists of a native C++/Qt application and provides an intuitive frontend for defining input distributions,
generating design of experiments, building surrogate models, performing reliability and sensitivity analysis, and managing optimization or calibration workflows.
It allows propagating uncertainties through Python, Symbolic, code wrapping via file I/O, or FMI models.

## Build
The library is built using the CMake build system, to configure and build:
```bash
cmake --preset=linux-debug  # only if the build/ folder does not exist; to switch preset, remove build/ first
cmake --build build --target install --parallel $(( $(nproc) / 2 ))
```

## C++ library
- C++ library is located in `lib/src/`
- The subfolder `lib/src/base/` is made the core objects, where the uncertainty computations are done, mainly with OpenTURNS library
- The subfolders `lib/src/model/` and `lib/src/view/` separate model/view objects of the GUI interface and relies mainly on the Qt framework
- The library uses C++17 standard
- The GUI is scriptable from Python; the GUI reacts from Python scripts via the embedded console when base objects are modified 

## Python bindings
- The C++ base/ library is exposed to Python via SWIG
- SWIG interface entries for each class live in `python/src/*.i`
- Docstring documentation files `python/src/*_doc.i` are part of the Python bindings
- Python tests are located in `python/test/`
- Always rebuild before testing changes: `cmake --build build --target install --parallel $(( $(nproc) / 2 ))`
- Test bindings from the install dir: `PYTHONPATH=$PWD/build/install/lib/python3.*/site-packages python3 -c "import openturns as ot; print(ot.__version__)"`

## Tests
- Tests run from the `build/` folder with CTest, e.g. `ctest --output-on-failure -j $(( $(nproc) / 2 ))` from `build/`
- Base objects can be mostly tested from Python, but view objects are tested from C++ so test binaries must be built first: `cmake --build --target tests`

## Documentation
- HTML documentation is built with Sphinx from `python/doc/`; API docstrings live in `python/src/*_doc.i`
