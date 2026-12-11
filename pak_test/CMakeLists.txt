find_package(fmt REQUIRED)

# Both consteval and runtime tests.
add_library(pak_test_lib OBJECT)
target_sources(pak_test_lib PUBLIC FILE_SET CXX_MODULES FILES pak_test.cpp)
target_link_libraries(pak_test_lib PUBLIC pak::pak)
target_link_libraries(pak_test_lib PRIVATE fmt::fmt)
target_compile_definitions(pak_test_lib PUBLIC PAK_TEST_CONSTEVAL=1)

# Suffixed '_r' only for runtime tests.
#
# Two different precompiled headers are needed
# for this, and thus two different libraries.
add_library(pak_test_lib_r OBJECT)
target_sources(pak_test_lib_r PUBLIC FILE_SET CXX_MODULES FILES pak_test.cpp)
target_link_libraries(pak_test_lib_r PUBLIC pak::pak)
target_link_libraries(pak_test_lib_r PRIVATE fmt::fmt)
target_compile_definitions(pak_test_lib_r PUBLIC PAK_TEST_CONSTEVAL=0)

set_target_properties(pak_test_lib_r PROPERTIES
    EXCLUDE_FROM_ALL ON
)

pak_add_warnings(pak_test_lib)
pak_add_warnings(pak_test_lib_r)

add_custom_target(pak_tests)
add_custom_target(pak_tests_r)

set_target_properties(pak_tests_r PROPERTIES
    EXCLUDE_FROM_ALL ON
)

function (pak_test target)

    string(REPLACE "/" "_" escaped_target ${target})

    cmake_path(GET target PARENT_PATH test_directory)
    cmake_path(GET target FILENAME    test_name)

    # Both consteval and runtime tests.
    add_executable(test_${escaped_target} ${target}.cpp)
    target_link_libraries(test_${escaped_target} pak_test_lib)
    pak_add_warnings(test_${escaped_target})

    set_target_properties(test_${escaped_target} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${test_directory}"
        OUTPUT_NAME              ${test_name}
    )

    add_test(NAME ${target}
        COMMAND test_${escaped_target}

        WORKING_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/${test_directory}
    )

    add_dependencies(pak_tests test_${escaped_target})

    # Suffixed '_r' for only runtime tests.
    add_executable(test_${escaped_target}_r ${target}.cpp)
    target_link_libraries(test_${escaped_target}_r pak_test_lib_r)
    pak_add_warnings(test_${escaped_target}_r)

    set_target_properties(test_${escaped_target}_r PROPERTIES
        EXCLUDE_FROM_ALL ON

        RUNTIME_OUTPUT_DIRECTORY "${test_directory}"
        OUTPUT_NAME              ${test_name}_r
    )

    add_test(NAME ${target}_r
        COMMAND test_${escaped_target}_r

        WORKING_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/${test_directory}

        CONFIGURATIONS runtime
    )

    add_dependencies(pak_tests_r test_${escaped_target}_r)

endfunction ()
