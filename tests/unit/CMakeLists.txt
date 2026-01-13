# Basic unit test
add_executable(test_basic test_basic.cpp)

target_link_libraries(test_basic
    PRIVATE
        Qt6::Core
        Qt6::Qml
        ${SWIPL_LIBRARIES}
)

target_include_directories(test_basic
    PRIVATE
        ${CMAKE_SOURCE_DIR}/include
        ${SWIPL_INCLUDE_DIRS}
)

# Link against the plugin source files directly (not the QML module)
target_sources(test_basic PRIVATE
    ${CMAKE_SOURCE_DIR}/src/qmlprologengine.cpp
    ${CMAKE_SOURCE_DIR}/src/qmlprologtypeconverter.cpp
    ${CMAKE_SOURCE_DIR}/include/qmlprolog/qmlprologengine.h
)

add_test(NAME test_basic COMMAND test_basic)
