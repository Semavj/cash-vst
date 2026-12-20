cash_add_plugin(CashRack
    PRODUCT_NAME "Cash Rack"
    PLUGIN_CODE Crck
    DESCRIPTION "Cash Rack all-in-one vocal and mix host"
    AAX_CATEGORY AAX_ePlugInCategory_Effect
)

target_sources(CashRack
    PRIVATE
        CashRackProcessor.cpp
        CashRackEditor.cpp
)

target_include_directories(CashRack PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
