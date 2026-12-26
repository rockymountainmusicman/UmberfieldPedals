cmake_minimum_required(VERSION 3.22)

project(UmberfieldPedals VERSION 0.1.3 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.12
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

# ---- one call for each pedal: folder, product name, four-letter code, one line about it, sources, link libraries ----
function(umberfield_pedal target folder product code description)
    cmake_parse_arguments(P "" "CHECK" "SOURCES;LIBS;CATEGORIES" ${ARGN})
    if(NOT P_CATEGORIES)
        set(P_CATEGORIES Fx Distortion)
    endif()
    string(TOLOWER ${target} id)
    juce_add_plugin(${target}
        COMPANY_NAME "Umberfield Audio"
        PLUGIN_MANUFACTURER_CODE Ufau
        PLUGIN_CODE ${code}
        FORMATS VST3 Standalone AU
        PLUGIN_NAME "${product}"
        PRODUCT_NAME "${product}"
        DESCRIPTION "${description}"
        BUNDLE_ID com.umberfieldaudio.${id}
        MICROPHONE_PERMISSION_ENABLED TRUE
        MICROPHONE_PERMISSION_TEXT "${product} needs your audio input to process it."
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
        VST3_CATEGORIES ${P_CATEGORIES}
        ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/${folder}/icon/icon.png")

    # JUCE has just made an .ico or .icns from icon.png. Ours go in their place: they have a simpler drawing for the small sizes.
    get_target_property(icon_file ${target} JUCE_ICON_FILE)
    if(icon_file)
        get_filename_component(ext "${icon_file}" EXT)
        configure_file("${CMAKE_CURRENT_SOURCE_DIR}/${folder}/icon/icon${ext}" "${icon_file}" COPYONLY)
    endif()

    target_sources(${target} PRIVATE ${P_SOURCES})
    target_compile_definitions(${target} PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 $<$<PLATFORM_ID:Windows>:JUCE_ASIO=1>)
    target_link_libraries(${target}
        PRIVATE juce::juce_audio_utils ${P_LIBS}
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

    # the standalone app's window: a maximize button, and a corner grip that stops at the edges of the screen
    target_sources(${target}_Standalone PRIVATE common/StandaloneApp.cpp)
    target_compile_definitions(${target}_Standalone PRIVATE JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1)

    # the panel to PNG, and the plugin's state, presets, bypass and mono checks:
    #   cmake --build build --target <target>Check, then run it with a folder to draw into (on Linux without a screen: xvfb-run)
    juce_add_console_app(${target}Check PRODUCT_NAME "${target}Check")
    set_target_properties(${target}Check PROPERTIES EXCLUDE_FROM_ALL TRUE)
    set(check tests/PluginTest.cpp)
    if("${target}" STREQUAL "TheBulbsTwo")
        set(check tests/BulbsTwoPluginTest.cpp)
    endif()
    if(P_CHECK)
        set(check ${P_CHECK})
    endif()
    target_sources(${target}Check PRIVATE ${check} ${P_SOURCES})
    target_compile_definitions(${target}Check PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(${target}Check PRIVATE juce::juce_audio_utils ${P_LIBS} juce::juce_recommended_config_flags)
endfunction()

juce_add_binary_data(PedalFonts NAMESPACE PedalFonts HEADER_NAME PedalFonts.h SOURCES
    assets/fonts/Barlow-Medium.ttf assets/fonts/Barlow-SemiBold.ttf
    assets/fonts/Limelight-Regular.ttf assets/fonts/Yesteryear-Regular.ttf assets/fonts/IMFellEnglishSC.ttf)

umberfield_pedal(TheUsher   usher   "The Usher"   Ushr "Two-stage blues overdrive" SOURCES usher/Usher.cpp common/Processor.cpp LIBS PedalFonts)
umberfield_pedal(BurntUmber umber   "Burnt Umber" Umbr "Mid-forward overdrive"     SOURCES umber/Umber.cpp common/Processor.cpp LIBS PedalFonts)
umberfield_pedal(TheUlysses ulysses "The Ulysses" Ulys "Hard distortion"           SOURCES ulysses/Ulysses.cpp common/Processor.cpp LIBS PedalFonts)
juce_add_binary_data(HenArt NAMESPACE HenArt HEADER_NAME HenArt.h SOURCES hen/art/hen-ink.png)
umberfield_pedal(FreeRangeHen hen "Free Range Hen" Frhn "Germanium treble booster" SOURCES hen/Hen.cpp common/Processor.cpp LIBS PedalFonts HenArt)
umberfield_pedal(TheStrongman strongman "The Strongman" Stmn "Germanium fuzz" SOURCES strongman/Strongman.cpp common/Processor.cpp LIBS PedalFonts)
umberfield_pedal(Umberstein umberstein "Umberstein" Ubst "Parallel shelves sewn to a harmonics circuit" SOURCES umberstein/Umberstein.cpp LIBS PedalFonts CATEGORIES Fx EQ CHECK tests/UmbersteinPluginTest.cpp)
# The Bulbs Two has two panels with the same knobs in the same places: the 1940s table radio, and the plain one it began with (-DBULBS_TWO_PLAIN_PANEL=ON)
option(BULBS_TWO_PLAIN_PANEL "Build The Bulbs Two with its plain panel" OFF)
juce_add_binary_data(BulbsTwoFonts NAMESPACE BulbsTwoFonts HEADER_NAME BulbsTwoFonts.h SOURCES
    assets/fonts/GrandHotel-Regular.ttf assets/fonts/Federo-Regular.ttf assets/fonts/Barlow-Medium.ttf assets/fonts/Barlow-SemiBold.ttf)
set(bulbs_two_editor bulbstwo/PluginEditor.cpp)
if(BULBS_TWO_PLAIN_PANEL)
    set(bulbs_two_editor bulbstwo/plain/PluginEditor.cpp)
endif()
umberfield_pedal(TheBulbsTwo bulbstwo "The Bulbs Two" Blb2 "Tube saturator with six more tubes" SOURCES bulbstwo/PluginProcessor.cpp ${bulbs_two_editor} LIBS juce::juce_dsp BulbsTwoFonts)
if(BULBS_TWO_PLAIN_PANEL)
    target_compile_definitions(TheBulbsTwo PRIVATE BULBS_TWO_PLAIN_PANEL=1)
    target_compile_definitions(TheBulbsTwoCheck PRIVATE BULBS_TWO_PLAIN_PANEL=1)
endif()

# the circuits alone, without JUCE
enable_testing()
add_executable(PedalDspTest tests/DspTest.cpp)
add_test(NAME PedalDspTest COMMAND PedalDspTest)
add_executable(BulbsTwoDspTest tests/BulbsTwoDspTest.cpp)
add_test(NAME BulbsTwoDspTest COMMAND BulbsTwoDspTest)
add_executable(HenDspTest tests/HenDspTest.cpp)
add_test(NAME HenDspTest COMMAND HenDspTest)
add_executable(StrongmanDspTest tests/StrongmanDspTest.cpp)
add_test(NAME StrongmanDspTest COMMAND StrongmanDspTest)
add_executable(UmbersteinDspTest tests/UmbersteinDspTest.cpp)
add_test(NAME UmbersteinDspTest COMMAND UmbersteinDspTest)
