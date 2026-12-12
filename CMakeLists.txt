cmake_minimum_required(VERSION 3.22)
project(SNEEZE VERSION 0.1.0)

set_property(DIRECTORY APPEND PROPERTY CMAKE_DEFAULT_TARGET SNEEZE_Standalone)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ── JUCE ──────────────────────────────────────────────────────────────────────
add_subdirectory(/Users/nathanbalducci/JUCE /Users/nathanbalducci/JUCE/SNEEZE/build/JUCE)

# ── chowdsp_wdf (header-only) ─────────────────────────────────────────────────
add_subdirectory(libs/chowdsp_wdf)

# ── Vulkan ────────────────────────────────────────────────────────────────────
find_package(Vulkan REQUIRED)

# ── GLM (header-only math) ────────────────────────────────────────────────────
include(FetchContent)
FetchContent_Declare(
  glm
  GIT_REPOSITORY https://github.com/g-truc/glm.git
  GIT_TAG        1.0.1
)
FetchContent_MakeAvailable(glm)

# ── Shader compilation ────────────────────────────────────────────────────────
find_program(GLSLC glslc HINTS ENV VULKAN_SDK PATH_SUFFIXES bin)
if(NOT GLSLC)
  message(FATAL_ERROR "glslc not found — install the Vulkan SDK and ensure it is on PATH.")
endif()

set(SHADER_SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/Source/Shaders)
set(SHADER_BIN_DIR ${CMAKE_CURRENT_BINARY_DIR}/shaders)
file(MAKE_DIRECTORY ${SHADER_BIN_DIR})

set(SHADER_SOURCES
  ${SHADER_SRC_DIR}/grid3d.vert
  ${SHADER_SRC_DIR}/grid3d.frag
)

set(SHADER_OUTPUTS)
foreach(SHADER ${SHADER_SOURCES})
  get_filename_component(SHADER_NAME ${SHADER} NAME)
  set(SPV ${SHADER_BIN_DIR}/${SHADER_NAME}.spv)
  add_custom_command(
    OUTPUT  ${SPV}
    COMMAND ${GLSLC} ${SHADER} -o ${SPV}
    DEPENDS ${SHADER}
    COMMENT "Compiling shader: ${SHADER_NAME}"
  )
  list(APPEND SHADER_OUTPUTS ${SPV})
endforeach()

add_custom_target(SNEEZEShaders DEPENDS ${SHADER_OUTPUTS})

# ── Plugin target ─────────────────────────────────────────────────────────────
juce_add_plugin(SNEEZE
    COMPANY_NAME "HSDX"
    BUNDLE_ID "com.hsdx.sneeze"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE Hsdx
    PLUGIN_CODE Snze
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "SNEEZE"
)

add_dependencies(SNEEZE SNEEZEShaders)
juce_generate_juce_header(SNEEZE)

target_sources(SNEEZE PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/VulkanRenderer.cpp
    Source/VulkanSurface.mm
)

# Compile the .mm file as Objective-C++
set_source_files_properties(Source/VulkanSurface.mm PROPERTIES
    COMPILE_FLAGS "-x objective-c++"
)

target_compile_definitions(SNEEZE PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_STRICT_REFCOUNTEDPOINTER=1
)

# SNEEZE_SHADER_DIR tells VulkanRenderer.cpp where to load compiled SPIR-V from.
target_compile_definitions(SNEEZE PRIVATE
    SNEEZE_SHADER_DIR="${SHADER_BIN_DIR}"
)

target_include_directories(SNEEZE PRIVATE
    ${Vulkan_INCLUDE_DIRS}
)

target_link_libraries(SNEEZE PRIVATE
    chowdsp_wdf
    Vulkan::Vulkan
    glm::glm
    juce::juce_audio_basics
    juce::juce_audio_devices
    juce::juce_audio_formats
    juce::juce_audio_plugin_client
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_core
    juce::juce_data_structures
    juce::juce_events
    juce::juce_graphics
    juce::juce_gui_basics
    juce::juce_gui_extra
    "-framework QuartzCore"
    "-framework Metal"
)

add_custom_target(run
    COMMAND $<TARGET_FILE:SNEEZE_Standalone>
    DEPENDS SNEEZE_Standalone
    USES_TERMINAL
)
