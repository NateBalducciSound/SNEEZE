# SNEEZE
A chiptune plugin inspired by NESVST by Matt Montag. Includes most of the same features besides the DCPM audio, but has ADSR control and a fully Vulkan GUI.

---

## Building SNEEZE

### Dependencies

You will need to download or clone the following before building:

| Library | Link | Notes |
|---|---|---|
| JUCE | https://github.com/juce-framework/JUCE | Clone or download to a known location on your machine |
| Vulkan SDK | https://vulkan.lunarg.com/sdk/home | Install the SDK for your platform |
| chowdsp_wdf | https://github.com/Chowdhury-DSP/chowdsp_wdf | Included as a git submodule in `libs/` |
| chowdsp_utils | https://github.com/Chowdhury-DSP/chowdsp_utils | Included as a git submodule in `libs/` |
| GLM | https://github.com/g-truc/glm | Fetched automatically by CMake |

> **Note:** GLM is downloaded automatically during the CMake configure step — you do not need to clone it manually.

---

### Step 1 — Clone the repository

```bash
git clone --recurse-submodules https://github.com/NateBalducciSound/SNEEZE
cd SNEEZE
```

The `--recurse-submodules` flag will automatically pull in `chowdsp_wdf` and `chowdsp_utils` from the `libs/` folder.

If you already cloned without submodules, run:

```bash
git submodule update --init --recursive
```

---

### Step 2 — Install JUCE

Clone JUCE somewhere on your machine:

```bash
git clone https://github.com/juce-framework/JUCE
```

Then open `CMakeLists.txt` and update the JUCE path on this line to match where you cloned it:

```cmake
add_subdirectory(/path/to/your/JUCE ...)
```

---

### Step 3 — Install the Vulkan SDK

Download and install the Vulkan SDK from https://vulkan.lunarg.com/sdk/home.

Make sure `glslc` is on your system PATH after installation. You can verify with:

```bash
glslc --version
```

---

### Step 4 — Configure with CMake

From the root of the project:

```bash
cmake -DCMAKE_BUILD_TYPE=Release -B build
```

---

### Step 5 — Build

```bash
cmake --build build
```

Or using make:

```bash
make -C build
```

---

### Output

After building, the plugin artifacts will be located at:

- **VST3:** `build/SNEEZE_artefacts/VST3/SNEEZE.vst3`
- **AU:** `build/SNEEZE_artefacts/AU/SNEEZE.component`
- **Standalone:** `build/SNEEZE_artefacts/Standalone/SNEEZE.app`

---

### Building in CLion

1. Open CLion and select **Open** → navigate to the `SNEEZE` folder
2. CLion will detect the `CMakeLists.txt` automatically
3. Go to **Settings → Build, Execution, Deployment → CMake** and set the build type to `Release`
4. Click the build button or press **Ctrl+F9**
