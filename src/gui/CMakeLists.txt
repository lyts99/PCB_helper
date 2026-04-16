# pcb_gui - Qt GUI层

add_library(pcb_gui STATIC
    mainwindow.cpp
    gerber_view.cpp
    bom_table_model.cpp
)

target_include_directories(pcb_gui PUBLIC
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}
)

if(Qt6_FOUND)
    target_link_libraries(pcb_gui PRIVATE
        Qt6::Widgets Qt6::Core Qt6::Gui
        pcb_core
        pcb_p4
        pcb_tcl
    )
else()
    target_link_libraries(pcb_gui PRIVATE
        Qt5::Widgets Qt5::Core Qt5::Gui
        pcb_core
        pcb_p4
        pcb_tcl
    )
endif()

target_compile_definitions(pcb_gui PRIVATE PCB_GUI_EXPORTS)
