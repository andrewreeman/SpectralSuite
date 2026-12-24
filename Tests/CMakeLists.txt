# Acceptance tests for the SpectralSuite DSP core.
# These are headless juce::UnitTest classes run through the UnitTestRunner in TestRunner.cpp.

juce_add_console_app(SpectralSuiteTests PRODUCT_NAME "SpectralSuite Tests")

target_include_directories(SpectralSuiteTests
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_sources(SpectralSuiteTests
    PRIVATE
    TestRunner.cpp
    TestSupport.h
    UtilityTests.cpp
    FftWindowTests.cpp
    SpectralGateTests.cpp
    FrequencyShiftTests.cpp
    BinScramblerTests.cpp
    FftResizeTests.cpp
    FftResizeProductionTests.cpp
    FftSwitcherThreadTests.cpp
    ProjectReloadTests.cpp
    PhaseLockTests.cpp
    MorphTests.cpp
    MorphInteractorTests.cpp
    SSFTests.cpp
    FrequencyMagnetTests.cpp
    PitchInfoParserTests.cpp
    VersionCheckTests.cpp

    # Full shared framework: the switcher-exclusion tests construct the real
    # SpectralAudioPlugin, which needs the plugin, UI support and adapter
    # sources; every shared DSP source is part of this set.
    ${SHARED_SOURCES}
    ${CMAKE_CURRENT_SOURCE_DIR}/../BinScrambler/Source/BinScramblerParameters.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../BinScrambler/Source/BinScramblerInteractor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../PhaseLock/Source/PhaseLockParameters.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../PhaseLock/Source/PhaseLockInteractor.cpp

    # Per-plugin spectral processors under test
    ${CMAKE_CURRENT_SOURCE_DIR}/../SpectralGate/Source/SpectralGateFFTProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../FrequencyShift/Source/FrequencyShiftFFTProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../BinScrambler/Source/BinScramblerFFTProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../Morph/Source/MorphFFTProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../Morph/Source/MorphInteractor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../Morph/Source/MorphPluginParameters.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../Morph/Source/MorphSlider.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../SinusoidalShapedFilter/Source/SSF_FFTProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../FrequencyMagnet/Source/FrequencyMagnetFFTProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../FrequencyMagnet/Source/PitchInfoParser.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../PhaseLock/Source/PhaseLockFFTProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../PhaseLock/Source/LockState.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../PhaseLock/Source/TransitionState.cpp
)

# Test sources pull in shared UI headers that reference the BinaryData
# namespace, so the test target embeds the same resources as the plugins.
juce_add_binary_data(SpectralSuiteTestsData
    SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/../shared/resources/baseline-arrow_back-24px.svg
    ${CMAKE_CURRENT_SOURCE_DIR}/../shared/resources/baseline-info-24px.svg
    ${CMAKE_CURRENT_SOURCE_DIR}/../shared/resources/baseline-settings-20px.svg
)

# The root sets CMAKE_COMPILE_WARNING_AS_ERROR ON, but JUCE's own bundled
# third-party sources (harfbuzz etc.) do not build warning-free on every
# toolchain. Keep the global policy for plugin targets but opt this test app out.
set_target_properties(SpectralSuiteTests PROPERTIES COMPILE_WARNING_AS_ERROR OFF)

# Match the plugin builds: no web browser or curl, and share the version code.
# The shared sources reference the JucePlugin_* macros that the plugin targets
# get from juce_add_plugin; provide stand-in values for the test target.
target_compile_definitions(SpectralSuiteTests
    PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    VersionCode=${VERSION_CODE}
    JucePlugin_Name="SpectralSuiteTests"
    JucePlugin_Desc="SpectralSuite acceptance tests"
    JucePlugin_VersionString="${PROJECT_VERSION}"
    JucePlugin_WantsMidiInput=0
    JucePlugin_ProducesMidiOutput=0
    JucePlugin_IsMidiEffect=0
    JucePlugin_IsSynth=0
    # VersionCheckTests run queued messages with runDispatchLoopUntil.
    JUCE_MODAL_LOOPS_PERMITTED=1
)

juce_generate_juce_header(SpectralSuiteTests)

# Note: we intentionally do not link juce_recommended_warning_flags here.
# Those turn on -Werror -Wsign-conversion, which fights the idiomatic int-indexed
# loops used throughout the tests. Plugin targets still use the full warning set.
target_link_libraries(SpectralSuiteTests
    PRIVATE
    SpectralSuiteTestsData
    juce::juce_audio_utils
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
)

add_test(NAME SpectralSuiteTests COMMAND SpectralSuiteTests)
