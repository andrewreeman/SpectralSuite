cmake_minimum_required(VERSION 3.22)

# Oldest macOS the plugins load on. Must be set before project(); left unset, it
# defaults to the build machine's own macOS version.
# When changing it, also update expected_minos in .github/workflows/ci.yml (the
# CI check fails until they match) and tell users in CHANGES.md.
if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET 11.0 CACHE STRING "Minimum macOS version" FORCE)
endif()

project(SpectralSuite VERSION 2.3.1)
SET(VERSION_CODE 21)

# Link the MSVC C++ runtime statically so the Windows plugins need no Visual C++
# redistributable installed.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR}/libs)
include(cmake/cpm.cmake)
CPMAddPackage(
    NAME JUCE
    GIT_TAG 8.0.6
    VERSION 8.0.6
    GITHUB_REPOSITORY juce-framework/JUCE
    SOURCE_DIR ${LIB_DIR}/juce
)

include(shared/shared.cmake)
set(CMAKE_OSX_ARCHITECTURES arm64 x86_64)
# Warnings fail the build, unless explicitly overridden at configure time
# (the Windows CI job does this until its MSVC warning baseline is audited).
if(NOT DEFINED CMAKE_COMPILE_WARNING_AS_ERROR)
    set(CMAKE_COMPILE_WARNING_AS_ERROR ON)
endif()

function (add_plugin name description code displayName)
    juce_add_plugin("${name}"
        COMPANY_NAME "Stepwise"                          
        COMPANY_COPYRIGHT "2021"
        COMPANY_WEBSITE "www.andrewreeman.com"
        COMPANY_EMAIL "andrew.reeman@gmail.com"
        DESCRIPTION "${description}"
        IS_SYNTH FALSE                       
        NEEDS_MIDI_INPUT TRUE 
        NEEDS_MIDI_OUTPUT TRUE 
        IS_MIDI_EFFECT FALSE                 
        COPY_PLUGIN_AFTER_BUILD FALSE        
        PLUGIN_MANUFACTURER_CODE STPW               
        PLUGIN_CODE "${code}"                            # A unique four-character plugin id with exactly one upper-case character
        # GarageBand 10.3 requires the first letter to be upper-case, and the remaining letters to be lower-case
        FORMATS AU VST3 # The formats to build. Other valid formats are: AAX Unity VST AU AUv3
        VST3_CATEGORIES Fx
        AU_MAIN_TYPE kAudioUnitType_MusicEffect
        PRODUCT_NAME "${displayName}")

    target_compile_features("${name}" INTERFACE cxx_std_17)
    juce_generate_juce_header("${name}")

    target_compile_definitions("${name}"
        PUBLIC
        JUCE_WEB_BROWSER=0 
        JUCE_USE_CURL=0 
        JUCE_VST3_CAN_REPLACE_VST2=0
        VersionCode=${VERSION_CODE}
    )

    juce_add_binary_data("${name}Data" SOURCES ${SHARED_RESOURCES})

    target_link_libraries(${name}
        PRIVATE
        "${name}Data"
        juce::juce_audio_utils
        PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

endfunction()

add_subdirectory(BinScrambler)
add_subdirectory(FrequencyMagnet)
add_subdirectory(FrequencyShift)
add_subdirectory(Morph)
add_subdirectory(PhaseLock)
add_subdirectory(SinusoidalShapedFilter)
add_subdirectory(SpectralGate)

enable_testing()
add_subdirectory(Tests)
