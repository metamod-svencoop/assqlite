cmake_minimum_required(VERSION 3.21)
option(FORMAT_VALIDATION_ONLY "Configure formatting without compilers or native dependencies" OFF)
if(FORMAT_VALIDATION_ONLY)
    project(FormatValidation LANGUAGES NONE)
    include(cmake/FormatValidation.cmake)
    return()
endif()
include(cmake/Metamod.cmake)
project(assqlite LANGUAGES C CXX)
if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build configuration" FORCE)
endif()
include("${METAMOD_SOURCE_PATH}/cmake/SDK.cmake")
mmfg_configure_install_layout()
include(cmake/ASExt.cmake)
include(cmake/SQLite3.cmake)

add_library(assqlite SHARED
    src/CASBaseObject.cpp
    src/CASSQLGrid.cpp
    src/CASSQLItem.cpp
    src/CASSQLite.cpp
    src/assqlite.cpp
    src/dllapi.cpp
    src/engine_api.cpp
    src/h_export.cpp
    src/meta_api.cpp
)
mmfg_configure_target(assqlite)
target_link_libraries(assqlite PRIVATE ASExt::SDK assqlite_sqlite3)
if(WIN32)
    target_sources(assqlite PRIVATE src/dllmain.cpp)
    target_compile_definitions(assqlite PRIVATE ASSQLITE_EXPORTS)
endif()
mmfg_assign_source_groups(assqlite)

include(CTest)
if(BUILD_TESTING)
    add_executable(mmfg_test_assqlite tests/test_assqlite.cpp)
    target_compile_features(mmfg_test_assqlite PRIVATE cxx_std_17)
    target_link_libraries(mmfg_test_assqlite PRIVATE Metamod::SDK assqlite_sqlite3)
    if(MSVC)
        target_compile_definitions(mmfg_test_assqlite PRIVATE WIN32 _CRT_SECURE_NO_WARNINGS)
    elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        target_compile_definitions(mmfg_test_assqlite PRIVATE PLATFORM_POSIX LINUX _LINUX)
        if(CMAKE_SIZEOF_VOID_P EQUAL 8)
            target_compile_options(mmfg_test_assqlite PRIVATE -m64 -fno-exceptions -fno-rtti)
            target_link_options(mmfg_test_assqlite PRIVATE -m64 -static-libgcc -static-libstdc++)
        else()
            target_compile_options(mmfg_test_assqlite PRIVATE -m32 -fno-exceptions -fno-rtti)
            target_link_options(mmfg_test_assqlite PRIVATE -m32 -static-libgcc -static-libstdc++)
        endif()
        target_link_libraries(mmfg_test_assqlite PRIVATE dl)
    endif()
    add_dependencies(mmfg_test_assqlite assqlite)
    set_target_properties(mmfg_test_assqlite PROPERTIES FOLDER "Tests")
    add_test(NAME mmfg_test_assqlite COMMAND mmfg_test_assqlite "$<TARGET_FILE:assqlite>")
endif()

include(cmake/FormatValidation.cmake)
