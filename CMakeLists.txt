cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
project(Solar VERSION 0.1.0 LANGUAGES C CXX)
if(APPLE)
    enable_language(OBJC OBJCXX)
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(COPIAR_PLUGIN "Copia o plugin para ~/Library/Audio/Plug-Ins depois de compilar" OFF)
option(COMPILAR_TESTES "Compila os testes" OFF)

# Para usar uma copia local: -DFETCHCONTENT_SOURCE_DIR_JUCE=...
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 9.0.7 GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

set(FORMATOS VST3)
if(APPLE)
    list(APPEND FORMATOS AU)
endif()

file(GLOB WEB CONFIGURE_DEPENDS Web/*.html Web/*.js Web/*.css Web/*.ttf Web/massinha/*.webp)
juce_add_binary_data(SolarWeb SOURCES ${WEB})
set_target_properties(SolarWeb PROPERTIES POSITION_INDEPENDENT_CODE ON)

# PRODUCT_NAME, BUNDLE_ID e PLUGIN_CODE nao mudam: assim a versao nova substitui a antiga
# e os projetos salvos continuam abrindo.
juce_add_plugin(Solar
    PRODUCT_NAME "Solar"
    COMPANY_NAME "George Faria"
    BUNDLE_ID com.georgefaria.solar
    PLUGIN_MANUFACTURER_CODE Gfar
    PLUGIN_CODE Solr
    FORMATS ${FORMATOS}
    VST3_CATEGORIES Fx Tools
    AU_MAIN_TYPE kAudioUnitType_Effect
    NEEDS_WEB_BROWSER TRUE
    COPY_PLUGIN_AFTER_BUILD ${COPIAR_PLUGIN})

set(NUCLEO Source/Cerebro.cpp Source/Remoto.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_sources(Solar PRIVATE ${NUCLEO})
target_compile_definitions(Solar PUBLIC JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Solar PRIVATE juce::juce_audio_utils SolarWeb
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

if(COMPILAR_TESTES)
    foreach(t Testes Palco)
        juce_add_console_app(Solar${t} PRODUCT_NAME "Solar${t}" NEEDS_WEB_BROWSER TRUE)
        target_sources(Solar${t} PRIVATE Tests/${t}.cpp ${NUCLEO})
        target_include_directories(Solar${t} PRIVATE Source)
        target_compile_definitions(Solar${t} PRIVATE JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0 JucePlugin_Name="Solar")
        target_link_libraries(Solar${t} PRIVATE juce::juce_audio_utils SolarWeb juce::juce_recommended_config_flags)
    endforeach()
endif()
