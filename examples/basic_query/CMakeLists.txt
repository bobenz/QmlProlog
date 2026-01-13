cmake_minimum_required(VERSION 3.21)
project(basic_query_example VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Qt6 location
set(CMAKE_PREFIX_PATH "/opt/Qt/6.10.0/gcc_64")

find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick)

# Create executable
qt_add_executable(basic_query_example
    main.cpp
)

# Add QML module
qt_add_qml_module(basic_query_example
    URI BasicQueryExample
    VERSION 1.0
    QML_FILES main.qml
)

# Link libraries
target_link_libraries(basic_query_example PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
)

# Set import path to find our Prolog plugin
set_target_properties(basic_query_example PROPERTIES
    QT_QML_MODULE_URI BasicQueryExample
)

# Add the plugin directory to QML import path
set(QML_IMPORT_PATH "${CMAKE_BINARY_DIR}" CACHE STRING "" FORCE)
