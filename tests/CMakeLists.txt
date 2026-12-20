add_executable(cash_dsp_tests
    dsp_tests.cpp
)

target_link_libraries(cash_dsp_tests
    PRIVATE
        cash_dsp
        juce::juce_dsp
        juce::juce_audio_basics
        juce::juce_core
)

target_compile_definitions(cash_dsp_tests
    PRIVATE
        CASH_ASSET_DIR="${CMAKE_SOURCE_DIR}/assets"
)

add_test(NAME cash_dsp_tests COMMAND cash_dsp_tests)
