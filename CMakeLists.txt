cmake_minimum_required(VERSION 3.22)

project(EIIB_PLUGINS VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Mac: binario universal (Apple Silicon + Intel)
if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)
endif()

# JUCE: usa una copia local si pasas -DJUCE_DIR=/ruta/a/JUCE, si no la baja de GitHub
set(JUCE_DIR "" CACHE PATH "Ruta local a JUCE (opcional)")
if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} ${CMAKE_BINARY_DIR}/JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.6
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(EIIB_FORMATS AU VST3)
else()
    set(EIIB_FORMATS VST3)
endif()

option(EIIB_STANDALONE "Compilar también versión standalone (para probar sin DAW)" OFF)
if(EIIB_STANDALONE)
    list(APPEND EIIB_FORMATS Standalone)
endif()

# Fuentes del diseño cartoon, metidas dentro del plugin
juce_add_binary_data(EiiBFonts
    NAMESPACE BinaryData
    HEADER_NAME BinaryData.h
    SOURCES
        shared/fonts/LuckiestGuy-Regular.ttf
        shared/fonts/Fredoka-SemiBold.ttf)
set_target_properties(EiiBFonts PROPERTIES POSITION_INDEPENDENT_CODE ON)

# Opciones comunes para los tres plugins
function(eiib_configure_plugin target)
    target_include_directories(${target} PRIVATE ${CMAKE_SOURCE_DIR}/shared)
    target_compile_definitions(${target} PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)
    target_link_libraries(${target}
        PRIVATE
            EiiBFonts
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
endfunction()

add_subdirectory(plugins/Bombo)
add_subdirectory(plugins/Mutante)
add_subdirectory(plugins/Vaiven)

option(EIIB_BUILD_TESTS "Compilar las pruebas offline del DSP" OFF)
if(EIIB_BUILD_TESTS)
    add_subdirectory(tests)
endif()
