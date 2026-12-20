cmake_minimum_required(VERSION 3.22)

# --- Plataforma -------------------------------------------------------------
# macOS: binario universal (Apple Silicon + Intel). Debe ir antes de project().
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "" FORCE)
endif()

# Windows: runtime de C++ enlazado de forma estatica (el usuario no necesita
# instalar el "Visual C++ Redistributable").
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(LiraInglesa VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(LIRA_STANDALONE  "Compilar tambien la app Standalone (solo para pruebas)" OFF)
option(LIRA_BUILD_TESTS "Compilar el test de render (audio + captura de la GUI)"  OFF)
set(LIRA_JUCE_DIR "" CACHE PATH "Ruta a una copia local de JUCE (si se deja vacio se descarga)")

# --- JUCE -------------------------------------------------------------------
if(LIRA_JUCE_DIR)
    add_subdirectory("${LIRA_JUCE_DIR}" juce EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.8
        GIT_SHALLOW    ON)
    FetchContent_MakeAvailable(JUCE)
endif()

# --- Plugin -----------------------------------------------------------------
set(LIRA_FORMATS VST3)
if(LIRA_STANDALONE)
    list(APPEND LIRA_FORMATS Standalone)
endif()

juce_add_plugin(LiraInglesa
    COMPANY_NAME                 "Lira Inglesa"
    PRODUCT_NAME                 "LIRA INGLESA"
    PLUGIN_NAME                  "LIRA INGLESA"
    BUNDLE_ID                    com.lirainglesa.plugin
    PLUGIN_MANUFACTURER_CODE     LrIn
    PLUGIN_CODE                  LiIn
    FORMATS                      ${LIRA_FORMATS}
    VST3_CATEGORIES              Instrument Synth
    IS_SYNTH                     TRUE
    NEEDS_MIDI_INPUT             TRUE
    NEEDS_MIDI_OUTPUT            FALSE
    IS_MIDI_EFFECT               FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS  FALSE
    COPY_PLUGIN_AFTER_BUILD      FALSE)

target_sources(LiraInglesa PRIVATE
    Source/LiraEngine.h
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.h
    Source/PluginEditor.cpp)

target_compile_definitions(LiraInglesa PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)

target_compile_options(LiraInglesa PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

target_link_libraries(LiraInglesa
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

# --- Test de render (opcional, no se usa en CI) -----------------------------
if(LIRA_BUILD_TESTS)
    juce_add_console_app(LiraRenderTest PRODUCT_NAME "LiraRenderTest")
    target_sources(LiraRenderTest PRIVATE
        Tests/RenderTest.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)
    target_compile_definitions(LiraRenderTest PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_include_directories(LiraRenderTest PRIVATE Source)
    target_link_libraries(LiraRenderTest
        PRIVATE juce::juce_audio_utils
        PUBLIC  juce::juce_recommended_config_flags)
endif()
