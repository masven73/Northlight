# CMake build for Linux and macOS (it also works on Windows).
# The Visual Studio solution (Northlight.slnx) stays the main Windows build. Nothing here needs editing
# when the code changes:
#   - source files are found by folder (Source/, Tests/);
#   - plugin name, codes, version and JUCE settings are read from Northlight.props.
#
#   cmake -B build -DCMAKE_BUILD_TYPE=Release
#   cmake --build build --config Release
#
# Output: build/Northlight_artefacts/<Config>/ (VST3/, Standalone/, AU/ on macOS)
#         build/Northlight_Tests_artefacts/<Config>/Northlight_Tests

cmake_minimum_required (VERSION 3.22)

# macOS: one build for Apple Silicon and Intel Macs, running on macOS 11 and later
set (CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Oldest macOS version to run on")
set (CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Mac processor types to build for")

# Release runtime linked in on Windows, as in Northlight.props
set (CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:DebugDLL>")

# ---- Settings from Northlight.props ------------------------------------------------------------
file (READ "${CMAKE_CURRENT_SOURCE_DIR}/Northlight.props" props)

# Value of a "Name=value;" line in the props file, without quotes
function (northlight_prop name outVar)
    if (NOT props MATCHES "[\r\n]${name}=\"?([^\";\r\n]*)\"?;")
        message (FATAL_ERROR "${name} not found in Northlight.props")
    endif()
    set (${outVar} "${CMAKE_MATCH_1}" PARENT_SCOPE)
endfunction()

# A code written as hex (0x4d73766e) back to the four characters JUCE's CMake expects ("Msvn")
function (northlight_code_prop name outVar)
    northlight_prop (${name} hex)
    set (chars "")
    foreach (shift 24 16 8 0)
        math (EXPR byte "(${hex} >> ${shift}) & 0xff")
        string (ASCII ${byte} char)
        string (APPEND chars "${char}")
    endforeach()
    set (${outVar} "${chars}" PARENT_SCOPE)
endfunction()

northlight_prop (JucePlugin_Name             pluginName)
northlight_prop (JucePlugin_Desc             pluginDesc)
northlight_prop (JucePlugin_Manufacturer     manufacturer)
northlight_prop (JucePlugin_VersionString    version)
northlight_prop (JucePlugin_CFBundleIdentifier bundleId)
northlight_code_prop (JucePlugin_ManufacturerCode manufacturerCode)
northlight_code_prop (JucePlugin_PluginCode       pluginCode)

# JUCE modules: every "JUCE_MODULE_AVAILABLE_<module>=1"
string (REGEX MATCHALL "JUCE_MODULE_AVAILABLE_juce_[a-z_]+=1" moduleLines "${props}")
set (juceModules "")
foreach (line IN LISTS moduleLines)
    string (REGEX REPLACE "JUCE_MODULE_AVAILABLE_(juce_[a-z_]+)=1" "juce::\\1" module "${line}")
    if (NOT module STREQUAL "juce::juce_audio_plugin_client")   # added by juce_add_plugin itself
        list (APPEND juceModules ${module})
    endif()
endforeach()

# JUCE options: every other "JUCE_<OPTION>=value" (JUCE_ASIO, JUCE_VST3_CAN_REPLACE_VST2, ...)
string (REGEX MATCHALL "[\r\n]JUCE_[A-Z0-9_]+=[^;\r\n]*" optionLines "${props}")
set (juceOptions "")
foreach (line IN LISTS optionLines)
    string (STRIP "${line}" line)
    if (NOT line MATCHES "^JUCE_(MODULE_AVAILABLE_|GLOBAL_MODULE_SETTINGS_INCLUDED)")
        list (APPEND juceOptions "${line}")
    endif()
endforeach()

message (STATUS "Northlight ${version}: codes ${manufacturerCode}/${pluginCode}, options: ${juceOptions}")

# ---- Project -----------------------------------------------------------------------------------
project (Northlight VERSION ${version} LANGUAGES C CXX)

set (CMAKE_CXX_STANDARD 17)
set (CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory (JUCE)

set (formats VST3 Standalone)
if (APPLE)
    list (APPEND formats AU)   # Logic and GarageBand load only Audio Units
endif()

juce_add_plugin (Northlight
    PRODUCT_NAME "${pluginName}"
    DESCRIPTION "${pluginDesc}"
    COMPANY_NAME "${manufacturer}"
    BUNDLE_ID "${bundleId}"
    PLUGIN_MANUFACTURER_CODE "${manufacturerCode}"
    PLUGIN_CODE "${pluginCode}"
    VERSION "${version}"
    FORMATS ${formats}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Synth
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/docs/icon.png")

file (GLOB_RECURSE sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.h")
target_sources (Northlight PRIVATE ${sources})
target_include_directories (Northlight PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")
target_compile_definitions (Northlight PUBLIC ${juceOptions})

target_link_libraries (Northlight
    PRIVATE
        ${juceModules}
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if (MSVC)
    target_compile_options (Northlight PUBLIC /utf-8)
endif()

# ---- Unit tests --------------------------------------------------------------------------------
# Links the same code as the plugin (like Northlight_Tests.vcxproj): same headers and settings.
# A plain executable, not juce_add_console_app: that sets JUCE_STANDALONE_APPLICATION=1, which clashes with
# the plugin code's JUCE_STANDALONE_APPLICATION=JucePlugin_Build_Standalone.
add_executable (Northlight_Tests)
set_target_properties (Northlight_Tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/Northlight_Tests_artefacts/$<CONFIG>")

file (GLOB testSources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Tests/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/*.h")
target_sources (Northlight_Tests PRIVATE ${testSources})
target_include_directories (Northlight_Tests PRIVATE $<TARGET_PROPERTY:Northlight,INCLUDE_DIRECTORIES>)
target_compile_definitions (Northlight_Tests PRIVATE $<TARGET_PROPERTY:Northlight,COMPILE_DEFINITIONS>)
target_link_libraries (Northlight_Tests PRIVATE Northlight)

enable_testing()
add_test (NAME Northlight_Tests COMMAND Northlight_Tests)
