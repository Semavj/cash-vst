# Each standalone product is the same wrapper compiled against one Cash module.

set(CASH_STANDALONE_WRAPPER
    ${CMAKE_SOURCE_DIR}/plugins/common/CashStandaloneProcessor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/common/CashStandaloneEditor.cpp
)

function(cash_add_standalone target module_macro product_name plugin_code aax_category)
    cash_add_plugin(${target}
        PRODUCT_NAME "${product_name}"
        PLUGIN_CODE ${plugin_code}
        DESCRIPTION "${product_name} from the Cash vocal suite"
        AAX_CATEGORY ${aax_category}
    )
    target_sources(${target} PRIVATE ${CASH_STANDALONE_WRAPPER})
    target_compile_definitions(${target} PRIVATE CASH_STANDALONE_MODULE=${module_macro})
    target_include_directories(${target} PRIVATE ${CMAKE_SOURCE_DIR}/plugins/common)
endfunction()

cash_add_standalone(CashGate   CashGate   "Cash Gate"   Cgat Dynamics)
cash_add_standalone(CashEQ     CashEQ     "Cash EQ"     Ceqq EQ)
cash_add_standalone(CashDeEss  CashDeEss  "Cash DeEss"  Cdss Dynamics)
cash_add_standalone(CashComp   CashComp   "Cash Comp"   Ccmp Dynamics)
cash_add_standalone(CashLevel  CashLevel  "Cash Level"  Clvl Dynamics)
cash_add_standalone(CashSat    CashSat    "Cash Sat"    Csat Harmonic)
cash_add_standalone(CashFlange CashFlange "Cash Flange" Cflg Modulation)
cash_add_standalone(CashDelay  CashDelay  "Cash Delay"  Cdly Delay)
cash_add_standalone(CashVerb   CashVerb   "Cash Verb"   Cvrb Reverb)
cash_add_standalone(CashDouble CashDouble "Cash Double" Cdbl Modulation)
cash_add_standalone(CashBus    CashBus    "Cash Bus"    Cbus Dynamics)
cash_add_standalone(CashLimit  CashLimit  "Cash Limit"  Clim Dynamics)
cash_add_standalone(CashMaster CashMaster "Cash Master" Cmas Dynamics)
cash_add_standalone(CashTune   CashTune   "Cash Tune"   Ctun PitchShift)
