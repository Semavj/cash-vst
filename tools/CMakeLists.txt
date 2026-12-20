add_executable(cash_ui_snapshots
    cash_ui_snapshots.cpp
    ${CMAKE_SOURCE_DIR}/plugins/common/CashStandaloneProcessor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/common/CashStandaloneEditor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CashRack/CashRackProcessor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CashRack/CashRackEditor.cpp
)

target_include_directories(cash_ui_snapshots
    PRIVATE
        ${CMAKE_SOURCE_DIR}
        ${CMAKE_SOURCE_DIR}/plugins/common
        ${CMAKE_SOURCE_DIR}/plugins/CashRack
)

target_compile_definitions(cash_ui_snapshots
    PRIVATE
        CASH_UI_SNAPSHOT=1
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_MODAL_LOOPS_PERMITTED=1
)

target_link_libraries(cash_ui_snapshots
    PRIVATE
        cash_ui
        cash_dsp
        CashAssets
        juce::juce_audio_utils
        juce::juce_gui_extra
)
