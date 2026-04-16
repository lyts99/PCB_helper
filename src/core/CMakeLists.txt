# pcb_core - 核心业务层（不依赖Qt，纯C++）

add_library(pcb_core STATIC
    gerber_parser.cpp
    bom_parser.cpp
    dfm_engine.cpp
)

target_include_directories(pcb_core PUBLIC
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_BINARY_DIR}
)

target_compile_definitions(pcb_core PRIVATE PCB_CORE_EXPORTS)

set_target_properties(pcb_core PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    CXX_VISIBILITY_PRESET hidden
)
