# freebass_add_presets(<target> <folder>): every .396preset file in <folder> becomes a factory preset
# (the same as 396 Core's core396_add_presets, which only exists when the Core is built on its own)
function(freebass_add_presets target folder)
    file(GLOB_RECURSE _fb_presets CONFIGURE_DEPENDS "${folder}/*.396preset")
    if(_fb_presets)
        juce_add_binary_data(${target}_FactoryPresets
            HEADER_NAME FactoryPresets.h
            NAMESPACE FactoryPresets
            SOURCES ${_fb_presets})
        set_target_properties(${target}_FactoryPresets PROPERTIES POSITION_INDEPENDENT_CODE ON)
        target_link_libraries(${target} PRIVATE ${target}_FactoryPresets)
        target_compile_definitions(${target} PRIVATE CORE396_FACTORY_PRESETS=1)
    endif()
endfunction()
