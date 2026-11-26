juce_add_console_app(DspTests PRODUCT_NAME "DspTests")

target_sources(DspTests PRIVATE DspTests.cpp)

target_include_directories(DspTests PRIVATE
    ${CMAKE_SOURCE_DIR}/plugins/Bombo/Source
    ${CMAKE_SOURCE_DIR}/plugins/Mutante/Source
    ${CMAKE_SOURCE_DIR}/plugins/Vaiven/Source)

target_compile_definitions(DspTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)

target_link_libraries(DspTests PRIVATE
    juce::juce_audio_formats
    juce::juce_dsp
    juce::juce_recommended_config_flags)
