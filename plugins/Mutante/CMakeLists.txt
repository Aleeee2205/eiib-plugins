juce_add_plugin(Mutante
    COMPANY_NAME "EiiB Music"
    BUNDLE_ID com.eiibmusic.mutante
    PLUGIN_MANUFACTURER_CODE Eiib
    PLUGIN_CODE Mtnt
    FORMATS ${EIIB_FORMATS}
    PRODUCT_NAME "Mutante"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx "Pitch Shift"
    AU_MAIN_TYPE kAudioUnitType_Effect)

target_sources(Mutante PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

eiib_configure_plugin(Mutante)
