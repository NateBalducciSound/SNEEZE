# SNEEZE
A chiptune plugin inspired by NESVST by Matt Montag. Has ADSR control and a Vulkan-rendered GUI.

---

## How to Build

### What you need

- [JUCE](https://github.com/juce-framework/JUCE) — clone it somewhere on your machine
- [Vulkan SDK](https://vulkan.lunarg.com/sdk/home) — install it and make sure `glslc` is on your PATH
- CMake 3.22+

### Clone the repo

```bash
git clone --recurse-submodules https://github.com/NateBalducciSound/SNEEZE
cd SNEEZE
```

The `--recurse-submodules` flag pulls in `chowdsp_wdf` and `chowdsp_utils` automatically. GLM is also downloaded automatically by CMake.

### Point CMake to your JUCE install

Open `CMakeLists.txt` and update this line with the path to wherever you cloned JUCE:

```cmake
add_subdirectory(/path/to/JUCE ...)
```

### Build

```bash
cmake -DCMAKE_BUILD_TYPE=Release -B build
cmake --build build
```

### Output

- `build/SNEEZE_artefacts/VST3/SNEEZE.vst3`
- `build/SNEEZE_artefacts/AU/SNEEZE.component`
- `build/SNEEZE_artefacts/Standalone/SNEEZE.app`
