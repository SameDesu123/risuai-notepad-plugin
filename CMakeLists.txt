cmake_minimum_required(VERSION 3.22)

project(RisuaiCbsNotepadPlugin
    VERSION 0.1.0
    DESCRIPTION "Notepad++ plugin helpers for Risuai CBS"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(risuai_cbs_core STATIC
    src/cbs/CbsToolkit.cpp)
target_include_directories(risuai_cbs_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include)

enable_testing()

add_executable(risuai_cbs_tests
    tests/CbsToolkitTests.cpp)
target_link_libraries(risuai_cbs_tests
    PRIVATE
        risuai_cbs_core)
add_test(NAME risuai_cbs_tests COMMAND risuai_cbs_tests)

if(WIN32)
    add_library(RisuaiCbs SHARED
        src/plugin/PluginDefinition.cpp
        src/plugin/dllmain.cpp)
    target_link_libraries(RisuaiCbs
        PRIVATE
            risuai_cbs_core
            user32)
    target_compile_definitions(RisuaiCbs
        PRIVATE
            UNICODE
            _UNICODE
            WIN32_LEAN_AND_MEAN
            NOMINMAX)
    set_target_properties(RisuaiCbs PROPERTIES
        OUTPUT_NAME "RisuaiCbs")

    install(TARGETS RisuaiCbs
        RUNTIME DESTINATION RisuaiCbs
        LIBRARY DESTINATION RisuaiCbs)
    install(FILES README.md LICENSE
        DESTINATION RisuaiCbs)
    install(FILES extras/RisuaiCBS.udl.xml
        DESTINATION RisuaiCbs)
endif()
