# Shared helper that builds one Cash plugin target from the DRY wrapper sources.

function(cash_add_plugin target)
    set(options)
    set(oneValueArgs PRODUCT_NAME PLUGIN_CODE DESCRIPTION AAX_CATEGORY)
    set(multiValueArgs)
    cmake_parse_arguments(CASH "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    if(NOT CASH_PRODUCT_NAME OR NOT CASH_PLUGIN_CODE)
        message(FATAL_ERROR "cash_add_plugin(${target}) requires PRODUCT_NAME and PLUGIN_CODE")
    endif()

    if(NOT CASH_DESCRIPTION)
        set(CASH_DESCRIPTION "${CASH_PRODUCT_NAME}")
    endif()
    if(NOT CASH_AAX_CATEGORY)
        set(CASH_AAX_CATEGORY "AAX_ePlugInCategory_Effect")
    endif()

    juce_add_plugin(${target}
        COMPANY_NAME "Cash Audio"
        BUNDLE_ID "com.cashaudio.${target}"
        PLUGIN_MANUFACTURER_CODE Cash
        PLUGIN_CODE ${CASH_PLUGIN_CODE}
        FORMATS ${CASH_PLUGIN_FORMATS}
        PRODUCT_NAME "${CASH_PRODUCT_NAME}"
        DESCRIPTION "${CASH_DESCRIPTION}"
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD ${CASH_COPY_PLUGIN_AFTER_BUILD}
        VST3_CATEGORIES Fx
        AU_MAIN_TYPE kAudioUnitType_Effect
        AAX_CATEGORY ${CASH_AAX_CATEGORY}
        NEEDS_WEB_BROWSER FALSE
        NEEDS_CURL FALSE
    )

    target_compile_definitions(${target}
        PUBLIC
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
            JUCE_VST3_CAN_REPLACE_VST2=0
            JUCE_DISPLAY_SPLASH_SCREEN=0
            JUCE_REPORT_APP_USAGE=0
    )

    target_link_libraries(${target}
        PRIVATE
            cash_ui
            cash_dsp
            CashAssets
            juce::juce_audio_utils
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags
    )
endfunction()
