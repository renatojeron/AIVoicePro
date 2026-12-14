cmake_minimum_required(VERSION 3.22)

project(AIVoicePro VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")   # runtime estático no Windows

# ---------------------------------------------------------------------------
# JUCE: use uma cópia local (-DJUCE_DIR=C:/JUCE) ou baixe automaticamente
set(JUCE_DIR "" CACHE PATH "Pasta do JUCE (opcional). Vazio = download automático")
set(JUCE_GIT_TAG "8.0.4" CACHE STRING "Versão do JUCE baixada automaticamente")
if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} ${CMAKE_BINARY_DIR}/JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        ${JUCE_GIT_TAG}
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

# ---------------------------------------------------------------------------
option(AIVP_STANDALONE "Gerar também a versão Standalone (.exe)" ON)
set(AIVP_FORMATS VST3)
if(AIVP_STANDALONE)
    list(APPEND AIVP_FORMATS Standalone)
endif()

juce_add_plugin(AIVoicePro
    COMPANY_NAME                "AI Voice Audio"
    COMPANY_WEBSITE             ""
    PLUGIN_MANUFACTURER_CODE    Aivp
    PLUGIN_CODE                 Avp1
    FORMATS                     ${AIVP_FORMATS}
    PRODUCT_NAME                "AI VOICE PRO"
    BUNDLE_ID                   com.aivoiceaudio.aivoicepro
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Dynamics EQ
    DESCRIPTION                 "Neural Voice Processor")

target_sources(AIVoicePro PRIVATE
    PluginProcessor.cpp
    PluginEditor.cpp)

target_include_directories(AIVoicePro PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_compile_definitions(AIVoicePro PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(AIVoicePro
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Bancada de testes offline do motor DSP (não depende do JUCE)
option(AIVP_BUILD_TESTS "Compilar a bancada de testes offline" ON)
if(AIVP_BUILD_TESTS)
    add_executable(AIVoiceProOfflineTest OfflineTest.cpp)
    target_include_directories(AIVoiceProOfflineTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
endif()

# Teste de host: carrega o VST3 compilado como um DAW (opcional)
option(AIVP_BUILD_HOST_TEST "Compilar o teste de host VST3" OFF)
if(AIVP_BUILD_HOST_TEST)
    juce_add_console_app(AIVoiceProHostTest PRODUCT_NAME "AIVoiceProHostTest")
    target_sources(AIVoiceProHostTest PRIVATE HostTest.cpp)
    target_compile_definitions(AIVoiceProHostTest PRIVATE
        JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(AIVoiceProHostTest PRIVATE
        juce::juce_audio_processors juce::juce_audio_formats
        juce::juce_recommended_config_flags)
endif()
