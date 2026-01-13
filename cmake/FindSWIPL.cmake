# FindSWIPL.cmake - Find SWI-Prolog installation
# This module finds the SWI-Prolog library and headers
#
# Variables set by this module:
#   SWIPL_FOUND        - TRUE if SWI-Prolog was found
#   SWIPL_INCLUDE_DIRS - Directory containing SWI-Prolog headers
#   SWIPL_LIBRARIES    - SWI-Prolog library to link against
#   SWIPL_VERSION      - Version of SWI-Prolog found

find_package(PkgConfig QUIET)
if(PKG_CONFIG_FOUND)
    pkg_check_modules(PC_SWIPL QUIET swipl)
endif()

# Find the include directory
find_path(SWIPL_INCLUDE_DIR
    NAMES SWI-Prolog.h SWI-cpp2.h
    PATHS
        ${PC_SWIPL_INCLUDE_DIRS}
        /usr/lib/swi-prolog/include
        /usr/local/lib/swi-prolog/include
        /opt/swi-prolog/include
        /usr/include/swipl
        /usr/local/include/swipl
    PATH_SUFFIXES
        swipl
    DOC "SWI-Prolog include directory"
)

# Find the library
find_library(SWIPL_LIBRARY
    NAMES swipl libswipl
    PATHS
        ${PC_SWIPL_LIBRARY_DIRS}
        /usr/lib/swi-prolog/lib/x86_64-linux
        /usr/lib/swi-prolog/lib/aarch64-linux
        /usr/lib/swi-prolog/lib
        /usr/local/lib/swi-prolog/lib
        /opt/swi-prolog/lib
        /usr/lib
        /usr/local/lib
    PATH_SUFFIXES
        x86_64-linux
        aarch64-linux
    DOC "SWI-Prolog library"
)

# Extract version information
if(SWIPL_INCLUDE_DIR AND EXISTS "${SWIPL_INCLUDE_DIR}/SWI-Prolog.h")
    file(STRINGS "${SWIPL_INCLUDE_DIR}/SWI-Prolog.h" SWIPL_VERSION_LINE
        REGEX "^#define[\t ]+PLVERSION[\t ]+")
    if(SWIPL_VERSION_LINE)
        string(REGEX REPLACE "^#define[\t ]+PLVERSION[\t ]+([0-9]+).*" "\\1"
            SWIPL_VERSION_NUM "${SWIPL_VERSION_LINE}")
        # Convert version number to readable format (e.g., 90209 -> 9.2.9)
        math(EXPR SWIPL_VERSION_MAJOR "${SWIPL_VERSION_NUM} / 10000")
        math(EXPR SWIPL_VERSION_MINOR "(${SWIPL_VERSION_NUM} / 100) % 100")
        math(EXPR SWIPL_VERSION_PATCH "${SWIPL_VERSION_NUM} % 100")
        set(SWIPL_VERSION "${SWIPL_VERSION_MAJOR}.${SWIPL_VERSION_MINOR}.${SWIPL_VERSION_PATCH}")
    endif()
endif()

# Handle standard arguments
include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(SWIPL
    REQUIRED_VARS SWIPL_LIBRARY SWIPL_INCLUDE_DIR
    VERSION_VAR SWIPL_VERSION
)

# Set output variables
if(SWIPL_FOUND)
    set(SWIPL_LIBRARIES ${SWIPL_LIBRARY})
    set(SWIPL_INCLUDE_DIRS ${SWIPL_INCLUDE_DIR})

    # Create imported target for modern CMake
    if(NOT TARGET SWIPL::swipl)
        add_library(SWIPL::swipl UNKNOWN IMPORTED)
        set_target_properties(SWIPL::swipl PROPERTIES
            IMPORTED_LOCATION "${SWIPL_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${SWIPL_INCLUDE_DIR}"
        )
    endif()

    message(STATUS "Found SWI-Prolog: ${SWIPL_LIBRARY} (version ${SWIPL_VERSION})")
endif()

# Mark variables as advanced
mark_as_advanced(SWIPL_INCLUDE_DIR SWIPL_LIBRARY)
