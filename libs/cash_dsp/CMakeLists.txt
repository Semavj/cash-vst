add_library(cash_dsp STATIC
    src/CashModule.cpp
    src/CashRackEngine.cpp
    src/CashPresets.cpp
    src/modules/CashGate.cpp
    src/modules/CashEQ.cpp
    src/modules/CashDeEss.cpp
    src/modules/CashComp.cpp
    src/modules/CashLevel.cpp
    src/modules/CashSat.cpp
    src/modules/CashFlange.cpp
    src/modules/CashDelay.cpp
    src/modules/CashVerb.cpp
    src/modules/CashDouble.cpp
    src/modules/CashBus.cpp
    src/modules/CashLimit.cpp
    src/modules/CashMaster.cpp
    src/modules/CashTune.cpp
)

target_include_directories(cash_dsp
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(cash_dsp PUBLIC cxx_std_20)

target_link_libraries(cash_dsp
    PUBLIC
        juce::juce_dsp
        juce::juce_audio_basics
        juce::juce_core
        juce::juce_data_structures
        juce::juce_events
)

target_compile_definitions(cash_dsp
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
)
