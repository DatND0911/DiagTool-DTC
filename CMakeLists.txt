cmake_minimum_required(VERSION 3.16)

project(DiagTool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Toggle linking with Vector API (MinGW can auto-generate import lib)
option(ENABLE_VECTOR_API "Enable linking with Vector XL API" ON)


find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

qt_standard_project_setup()

qt_add_executable(DiagTool
    main.cpp
    src/view/MainWindow.cpp
    src/view/MainWindow.h
    src/controller/DiagController.cpp
    src/controller/DiagController.h
    src/model/DTCModel.cpp
    src/model/DTCModel.h
    src/uds/VxlWrapper.cpp
    src/uds/VxlWrapper.h
    src/utils/DTCParser.cpp
    src/utils/DTCParser.h
)

target_include_directories(DiagTool
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/libs
)

## Select proper Vector vxlapi import library per toolchain/arch
set(VXLAPI_LIB "")
if (MINGW)
    # MinGW needs a GCC-compatible import lib (.a). For 64-bit, name commonly libvxlapi.a
    if (CMAKE_SIZEOF_VOID_P EQUAL 8)
        set(VXLAPI_LIB "${CMAKE_CURRENT_SOURCE_DIR}/libs/libvxlapi.a")
    else()
        set(VXLAPI_LIB "${CMAKE_CURRENT_SOURCE_DIR}/libs/libvxlapi32.a")
    endif()
elseif (MSVC)
    # MSVC uses .lib import libs. Use the 64-bit or 32-bit variant accordingly
    if (CMAKE_SIZEOF_VOID_P EQUAL 8)
        set(VXLAPI_LIB "${CMAKE_CURRENT_SOURCE_DIR}/libs/vxlapi64.lib")
    else()
        set(VXLAPI_LIB "${CMAKE_CURRENT_SOURCE_DIR}/libs/vxlapi.lib")
    endif()
endif()

# Custom target to generate MinGW import lib from Vector DLL using PowerShell script
if (MINGW)
    set(VECTOR_GEN_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/scripts/generate_libvxlapi_a.ps1")
    set(QT_MINGW64_ROOT "C:/Qt/6.9.1/mingw_64" CACHE PATH "Qt MinGW 64 folder (for gendef/dlltool)")
    set(VECTOR_XL_BIN   "C:/Users/Public/Documents/Vector/XL Driver Library 25.20.14.0/bin" CACHE PATH "Vector XL Driver bin folder containing vxlapi64.dll")

    if (CMAKE_SIZEOF_VOID_P EQUAL 8)
        # Only meaningful for 64-bit; output is libs/libvxlapi.a
        add_custom_command(
            OUTPUT "${VXLAPI_LIB}"
            COMMAND ${CMAKE_COMMAND} -E echo "Generating ${VXLAPI_LIB} via PowerShell script"
            COMMAND pwsh -NoProfile -ExecutionPolicy Bypass -File "${VECTOR_GEN_SCRIPT}" -QtMinGw64 "${QT_MINGW64_ROOT}" -VectorBin "${VECTOR_XL_BIN}" -OutDir "${CMAKE_CURRENT_SOURCE_DIR}/libs"
            DEPENDS "${VECTOR_GEN_SCRIPT}"
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
            COMMENT "Generate MinGW import library for Vector XL API"
            VERBATIM
        )
        add_custom_target(gen-vxlapi DEPENDS "${VXLAPI_LIB}")
    endif()
endif()

if (ENABLE_VECTOR_API)
    if (MINGW AND (CMAKE_SIZEOF_VOID_P EQUAL 8))
        # On MinGW x64, always try to link the .a we generate; ensure it's built first
        add_dependencies(DiagTool gen-vxlapi)
        message(STATUS "Vector API (MinGW) enabled: will link ${VXLAPI_LIB} (generated if missing)")
        target_link_libraries(DiagTool PRIVATE ${VXLAPI_LIB})
        target_compile_definitions(DiagTool PRIVATE USE_VECTOR_API=1)
    else()
        if (EXISTS "${VXLAPI_LIB}")
            message(STATUS "Linking Vector API lib: ${VXLAPI_LIB}")
            target_link_libraries(DiagTool PRIVATE ${VXLAPI_LIB})
            target_compile_definitions(DiagTool PRIVATE USE_VECTOR_API=1)
        else()
            message(STATUS "Vector API import lib not found at: ${VXLAPI_LIB}. Building with USE_VECTOR_API=0 (stubs).")
            target_compile_definitions(DiagTool PRIVATE USE_VECTOR_API=0)
        endif()
    endif()
else()
    message(STATUS "ENABLE_VECTOR_API=OFF: Building with stubs (USE_VECTOR_API=0)")
    target_compile_definitions(DiagTool PRIVATE USE_VECTOR_API=0)
endif()

target_link_libraries(DiagTool
    PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
)

set_target_properties(DiagTool PROPERTIES WIN32_EXECUTABLE TRUE)
