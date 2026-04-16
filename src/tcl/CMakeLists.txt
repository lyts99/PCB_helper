add_library(pcb_tcl STATIC
    tcl_engine.cpp
)
target_include_directories(pcb_tcl PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)
target_compile_definitions(pcb_tcl PUBLIC PCB_TCL_EXPORTS)

# Tcl 支持（可选）
# 增强的Tcl检测，支持Windows和其他平台
if(WIN32)
    # Windows平台上的Tcl检测
    set(TCL_ROOT $ENV{TCL_ROOT})
    if(NOT TCL_ROOT)
        set(TCL_ROOT "C:/Tcl")
    endif()

    find_path(TCL_INCLUDE_PATH tcl.h
        PATHS ${TCL_ROOT}/include
              $ENV{PATH}
        DOC "Tcl header file (tcl.h)"
    )

    find_library(TCL_LIBRARY tcl86t
        PATHS ${TCL_ROOT}/lib
              $ENV{PATH}
        DOC "Tcl library"
    )

    if(NOT TCL_LIBRARY)
        find_library(TCL_LIBRARY tcl
            PATHS ${TCL_ROOT}/lib
                  $ENV{PATH}
            DOC "Tcl library"
        )
    endif()

    if(TCL_INCLUDE_PATH AND TCL_LIBRARY)
        set(TCL_FOUND TRUE)
    endif()
else()
    # Unix/Linux/macOS 平台
    find_package(TCL QUIET)
endif()

if(TCL_FOUND)
    include_directories(${TCL_INCLUDE_PATH})
    target_link_libraries(pcb_tcl PRIVATE ${TCL_LIBRARY})
    target_compile_definitions(pcb_tcl PUBLIC HAVE_TCL=1)
    message(STATUS "Tcl support: ENABLED")
    message(STATUS "  Tcl include: ${TCL_INCLUDE_PATH}")
    message(STATUS "  Tcl library: ${TCL_LIBRARY}")
else()
    target_compile_definitions(pcb_tcl PUBLIC HAVE_TCL=0)
    message(STATUS "Tcl support: DISABLED (Tcl not found)")
    message(STATUS "  Set TCL_ROOT environment variable or install Tcl to enable")
endif()
