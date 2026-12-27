cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
project(Lunar VERSION 0.1.0 LANGUAGES C CXX)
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
juce_add_binary_data(LunarWeb SOURCES ${WEB})
set_target_properties(LunarWeb PROPERTIES POSITION_INDEPENDENT_CODE ON)

# O codigo continua Solr, de quando o plugin se chamava Solar: os projetos salvos naquela epoca
# pedem por ele. PRODUCT_NAME, BUNDLE_ID e PLUGIN_CODE nao mudam mais: assim a versao nova substitui a antiga
# e os projetos salvos continuam abrindo.
juce_add_plugin(Lunar
    PRODUCT_NAME "Lunar"
    COMPANY_NAME "George Faria"
    BUNDLE_ID com.georgefaria.lunar
    PLUGIN_MANUFACTURER_CODE Gfar
    PLUGIN_CODE Solr
    FORMATS ${FORMATOS}
    VST3_CATEGORIES Fx Tools
    AU_MAIN_TYPE kAudioUnitType_Effect
    NEEDS_WEB_BROWSER TRUE
    COPY_PLUGIN_AFTER_BUILD ${COPIAR_PLUGIN})

set(NUCLEO Source/Cerebro.cpp Source/Remoto.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_sources(Lunar PRIVATE ${NUCLEO})
target_compile_definitions(Lunar PUBLIC JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Lunar PRIVATE juce::juce_audio_utils LunarWeb
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

if(COMPILAR_TESTES)
    foreach(t Testes Palco)
        juce_add_console_app(Lunar${t} PRODUCT_NAME "Lunar${t}" NEEDS_WEB_BROWSER TRUE)
        target_sources(Lunar${t} PRIVATE Tests/${t}.cpp ${NUCLEO})
        target_include_directories(Lunar${t} PRIVATE Source)
        target_compile_definitions(Lunar${t} PRIVATE JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0 JucePlugin_Name="Lunar")
        target_link_libraries(Lunar${t} PRIVATE juce::juce_audio_utils LunarWeb juce::juce_recommended_config_flags)
    endforeach()
endif()
