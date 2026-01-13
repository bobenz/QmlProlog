cmake_minimum_required(VERSION 3.21)

project(QmlProlog VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Qt6 location
set(CMAKE_PREFIX_PATH "/opt/Qt/6.10.0/gcc_64")

# Add cmake module path for FindSWIPL.cmake
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")

# Find dependencies
find_package(Qt6 6.2 REQUIRED COMPONENTS Core Qml Quick)
find_package(SWIPL REQUIRED)

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)

# Define the QML module
qt_add_library(qmlprologplugin SHARED)

qt_add_qml_module(qmlprologplugin
    URI "Prolog"
    VERSION 1.0
    PLUGIN_TARGET qmlprologplugin
    SOURCES
        src/qmlprologengine.cpp
        src/qmlprologquery.cpp
        src/qmlprologknowledgebase.cpp
        src/qmlprologtypeconverter.cpp
        src/qmlprologasyncworker.cpp
        include/qmlprolog/qmlprologengine.h
        include/qmlprolog/qmlprologquery.h
        include/qmlprolog/qmlprologknowledgebase.h
        include/qmlprolog/qmlprologtypeconverter.h
        include/qmlprolog/qmlprologasyncworker.h
)

# Link against Qt and SWI-Prolog
target_link_libraries(qmlprologplugin
    PRIVATE
        Qt6::Core
        Qt6::Qml
        Qt6::Quick
        ${SWIPL_LIBRARIES}
)

target_include_directories(qmlprologplugin
    PRIVATE
        ${CMAKE_SOURCE_DIR}/include/qmlprolog
        ${SWIPL_INCLUDE_DIRS}
)

# Install rules
install(TARGETS qmlprologplugin
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# Build tests (optional)
option(BUILD_TESTS "Build unit tests" OFF)
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# Build examples (optional)
option(BUILD_EXAMPLES "Build examples" ON)
if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
