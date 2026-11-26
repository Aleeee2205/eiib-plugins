juce_add_plugin(Bombo
    COMPANY_NAME "EiiB Music"
    BUNDLE_ID com.eiibmusic.bombo
    PLUGIN_MANUFACTURER_CODE Eiib
    PLUGIN_CODE Bmbo
    FORMATS ${EIIB_FORMATS}
    PRODUCT_NAME "Bombo"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Dynamics
    AU_MAIN_TYPE kAudioUnitType_Effect)

target_sources(Bombo PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

eiib_configure_plugin(Bombo)
