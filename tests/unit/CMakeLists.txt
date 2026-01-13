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

# Query test
add_executable(test_query test_query.cpp)

target_link_libraries(test_query
    PRIVATE
        Qt6::Core
        Qt6::Qml
        ${SWIPL_LIBRARIES}
)

target_include_directories(test_query
    PRIVATE
        ${CMAKE_SOURCE_DIR}/include
        ${SWIPL_INCLUDE_DIRS}
)

# Link against the plugin source files directly
target_sources(test_query PRIVATE
    ${CMAKE_SOURCE_DIR}/src/qmlprologengine.cpp
    ${CMAKE_SOURCE_DIR}/src/qmlprologquery.cpp
    ${CMAKE_SOURCE_DIR}/src/qmlprologtypeconverter.cpp
    ${CMAKE_SOURCE_DIR}/include/qmlprolog/qmlprologengine.h
    ${CMAKE_SOURCE_DIR}/include/qmlprolog/qmlprologquery.h
)

add_test(NAME test_query COMMAND test_query)

# Knowledge base test
add_executable(test_knowledgebase test_knowledgebase.cpp)

target_link_libraries(test_knowledgebase
    PRIVATE
        Qt6::Core
        Qt6::Qml
        ${SWIPL_LIBRARIES}
)

target_include_directories(test_knowledgebase
    PRIVATE
        ${CMAKE_SOURCE_DIR}/include
        ${SWIPL_INCLUDE_DIRS}
)

# Link against the plugin source files directly
target_sources(test_knowledgebase PRIVATE
    ${CMAKE_SOURCE_DIR}/src/qmlprologengine.cpp
    ${CMAKE_SOURCE_DIR}/src/qmlprologquery.cpp
    ${CMAKE_SOURCE_DIR}/src/qmlprologknowledgebase.cpp
    ${CMAKE_SOURCE_DIR}/src/qmlprologtypeconverter.cpp
    ${CMAKE_SOURCE_DIR}/include/qmlprolog/qmlprologengine.h
    ${CMAKE_SOURCE_DIR}/include/qmlprolog/qmlprologquery.h
    ${CMAKE_SOURCE_DIR}/include/qmlprolog/qmlprologknowledgebase.h
)

add_test(NAME test_knowledgebase COMMAND test_knowledgebase)
