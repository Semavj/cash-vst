add_library(cash_ui STATIC
    src/CashHardware.cpp
    src/CashLookAndFeel.cpp
    src/CashMeter.cpp
    src/CashHeaderBar.cpp
    src/CashKnob.cpp
    src/CashModulePanel.cpp
    src/CashModuleEditors.cpp
    src/CashRackPanel.cpp
)

target_include_directories(cash_ui
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(cash_ui PUBLIC cxx_std_20)

target_link_libraries(cash_ui
    PUBLIC
        cash_dsp
        CashAssets
        juce::juce_gui_basics
        juce::juce_audio_processors
        juce::juce_audio_utils
)
