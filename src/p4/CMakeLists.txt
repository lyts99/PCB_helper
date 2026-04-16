add_library(pcb_p4 STATIC
    perforce_client.cpp
)
target_include_directories(pcb_p4 PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)
target_compile_definitions(pcb_p4 PRIVATE PCB_P4_EXPORTS)
