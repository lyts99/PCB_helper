cmake_minimum_required(VERSION 3.16)
project(PCB-Assistant LANGUAGES CXX VERSION 1.0.0)

# 编译选项
if(MSVC)
    add_compile_options(/W4 /WX- /utf-8 /Zc:__cplusplus /permissive- /std:c++17)
    add_definitions(-D_CRT_SECURE_NO_WARNINGS)
    add_definitions(-D_SILENCE_ALL_CXX17_DEPRECATION_WARNINGS)
else()
    add_compile_options(-Wall -Wextra -pedantic -Wno-unused-parameter -Wno-deprecated-copy)
endif()

# Qt6 requires C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 输出配置
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Qt6 配置（使用 AUTOMOC 代替 AUTOUIC/AUTORCC）
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# 查找Qt6（优先Qt6，兼容Qt5）
# 首先尝试Qt6
find_package(Qt6 COMPONENTS Widgets Core Gui QUIET)
if(Qt6_FOUND)
    message(STATUS "Using Qt6 (found at ${Qt6_DIR})")
    set(QT_LIBRARIES Qt6::Widgets Qt6::Core Qt6::Gui)
    set(QT_MAJOR_VERSION 6)
else()
    # 回退到Qt5
    find_package(Qt5 REQUIRED COMPONENTS Widgets Core Gui)
    message(STATUS "Using Qt5 (found at ${Qt5_DIR})")
    set(QT_LIBRARIES Qt5::Widgets Qt5::Core Qt5::Gui)
    set(QT_MAJOR_VERSION 5)
endif()

# 设置Qt CMake模块路径
set(CMAKE_AUTOMOC_RELAXED_MODE TRUE)

# 查找Tcl（可选）
find_package(TCL QUIET)
if(TCL_FOUND)
    message(STATUS "Tcl found: ${TCL_INCLUDE_PATH} / ${TCL_LIBRARY}")
    set(HAVE_TCL 1)
else()
    message(STATUS "Tcl not found — Tcl scripting support will be limited")
    set(HAVE_TCL 0)
endif()

# 生成版本头文件
set(VERSION_HEADER "${CMAKE_BINARY_DIR}/version.h")
file(WRITE "${VERSION_HEADER}" "#define PCB_ASSISTANT_VERSION_MAJOR ${PROJECT_VERSION_MAJOR}\n")
file(APPEND "${VERSION_HEADER}" "#define PCB_ASSISTANT_VERSION_MINOR ${PROJECT_VERSION_MINOR}\n")
file(APPEND "${VERSION_HEADER}" "#define PCB_ASSISTANT_VERSION_PATCH ${PROJECT_VERSION_PATCH}\n")
file(APPEND "${VERSION_HEADER}" "#define PCB_ASSISTANT_VERSION_STRING \"${PROJECT_VERSION}\"\n")
include_directories(${CMAKE_BINARY_DIR})

# 子模块
add_subdirectory(src/core)
add_subdirectory(src/p4)
add_subdirectory(src/tcl)
add_subdirectory(src/gui)

# 主可执行程序
add_executable(${PROJECT_NAME} main.cpp)

target_link_libraries(${PROJECT_NAME}
    pcb_core
    pcb_p4
    pcb_tcl
    pcb_gui
    ${QT_LIBRARIES}
)

# Windows 特定配置
if(WIN32)
    # 确保使用 Unicode
    add_definitions(-DUNICODE -D_UNICODE)
    # Windows 运行时库
    if(MSVC)
        set_target_properties(${PROJECT_NAME} PROPERTIES
            LINK_FLAGS "/SUBSYSTEM:WINDOWS"
        )
    endif()
endif()

# 安装规则
install(TARGETS ${PROJECT_NAME} DESTINATION bin)
install(DIRECTORY scripts/ DESTINATION share/pcb-assistant/scripts)
install(DIRECTORY res/ DESTINATION share/pcb-assistant/res OPTIONAL)

message(STATUS "========================================")
message(STATUS "PCB-Assistant v${PROJECT_VERSION}")
message(STATUS "========================================")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "Qt version: ${QT_MAJOR_VERSION}")
message(STATUS "Tcl support: ${HAVE_TCL}")
message(STATUS "Install prefix: ${CMAKE_INSTALL_PREFIX}")
message(STATUS "========================================")
