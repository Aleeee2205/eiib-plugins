juce_add_plugin(Vaiven
    COMPANY_NAME "EiiB Music"
    BUNDLE_ID com.eiibmusic.vaiven
    PLUGIN_MANUFACTURER_CODE Eiib
    PLUGIN_CODE Vavn
    FORMATS ${EIIB_FORMATS}
    PRODUCT_NAME "Vaiven"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Spatial
    AU_MAIN_TYPE kAudioUnitType_Effect)

target_sources(Vaiven PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

eiib_configure_plugin(Vaiven)
