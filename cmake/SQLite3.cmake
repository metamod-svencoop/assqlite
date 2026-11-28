include(FetchContent)
if(NOT DEFINED SQLITE3_SOURCE_PATH)
    set(SQLITE3_SOURCE_PATH "$ENV{SQLITE3_SOURCE_PATH}" CACHE PATH "Local SQLite3 amalgamation directory; empty fetches the pinned release")
endif()
if(SQLITE3_SOURCE_PATH)
    get_filename_component(SQLITE3_SOURCE_PATH "${SQLITE3_SOURCE_PATH}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
else()
    include("${CMAKE_CURRENT_LIST_DIR}/Revisions.cmake")
    FetchContent_Declare(mmfg_sqlite3
        URL "${MMFG_SQLITE3_URL}"
        URL_HASH "SHA256=${MMFG_SQLITE3_SHA256}"
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    FetchContent_MakeAvailable(mmfg_sqlite3)
    set(SQLITE3_SOURCE_PATH "${mmfg_sqlite3_SOURCE_DIR}")
endif()
foreach(file sqlite3.c sqlite3.h)
    if(NOT EXISTS "${SQLITE3_SOURCE_PATH}/${file}")
        message(FATAL_ERROR "SQLITE3_SOURCE_PATH is missing ${file}: ${SQLITE3_SOURCE_PATH}")
    endif()
endforeach()

if(NOT TARGET assqlite_sqlite3)
    add_library(assqlite_sqlite3 STATIC "${SQLITE3_SOURCE_PATH}/sqlite3.c")
    target_include_directories(assqlite_sqlite3 PUBLIC "${SQLITE3_SOURCE_PATH}")
    set_target_properties(assqlite_sqlite3 PROPERTIES
        POSITION_INDEPENDENT_CODE ON
        FOLDER "ThirdParty/SQLite3")
    target_compile_definitions(assqlite_sqlite3 PRIVATE
        SQLITE_THREADSAFE=1
        SQLITE_OMIT_LOAD_EXTENSION=1
        SQLITE_ENABLE_FTS5=1
        SQLITE_ENABLE_RTREE=1)
    if(MSVC)
        target_compile_options(assqlite_sqlite3 PRIVATE /w)
    elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        if(CMAKE_SIZEOF_VOID_P EQUAL 8)
            target_compile_options(assqlite_sqlite3 PRIVATE -m64 -fvisibility=hidden -w)
        else()
            target_compile_options(assqlite_sqlite3 PRIVATE -m32 -march=i686 -mtune=generic -msse -msse2 -fvisibility=hidden -w)
        endif()
        target_link_libraries(assqlite_sqlite3 PUBLIC pthread dl m)
    endif()
endif()
