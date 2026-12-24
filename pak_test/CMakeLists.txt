find_package(fmt REQUIRED)

function (pak_add_test_lib)

    cmake_parse_arguments(PARSE_ARGV 0 arg "" "TEST_CONSTEVAL" "")

    if (${arg_TEST_CONSTEVAL})

        set(target pak_test_lib)

        add_custom_target(pak_tests)

    else ()

        set(target pak_test_lib_r)

        add_custom_target(pak_tests_r)

        set_target_properties(pak_tests_r PROPERTIES
            EXCLUDE_FROM_ALL ON
        )

    endif ()

    add_library(${target} OBJECT)

    target_sources(${target}
        PUBLIC FILE_SET HEADERS
        BASE_DIRS ..
        FILES
            defines.hpp

        PUBLIC FILE_SET CXX_MODULES
        FILES
            pak_test.cpp
    )

    target_link_libraries(${target} PUBLIC  pak::pak)
    target_link_libraries(${target} PRIVATE fmt::fmt)

    if (${arg_TEST_CONSTEVAL})

        target_compile_definitions(${target} PUBLIC PAK_TEST_CONSTEVAL=1)

    else ()

        target_compile_definitions(${target} PUBLIC PAK_TEST_CONSTEVAL=0)

        set_target_properties(${target} PROPERTIES
            EXCLUDE_FROM_ALL ON
        )

    endif ()

    pak_add_warnings(${target})

endfunction ()

pak_add_test_lib(TEST_CONSTEVAL ON)
pak_add_test_lib(TEST_CONSTEVAL OFF)

function (pak_test target)

    string(REPLACE "/" "_" escaped_target ${target})

    cmake_path(GET target PARENT_PATH test_directory)

    # Both consteval and runtime tests.
    add_executable(test_${escaped_target} ${target}.cpp)
    target_link_libraries(test_${escaped_target} pak_test_lib)
    pak_add_warnings(test_${escaped_target})

    set_target_properties(test_${escaped_target} PROPERTIES
        OUTPUT_NAME ${target}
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

        OUTPUT_NAME ${target}_r
    )

    add_test(NAME ${target}_r
        COMMAND test_${escaped_target}_r

        WORKING_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/${test_directory}

        CONFIGURATIONS runtime
    )

    add_dependencies(pak_tests_r test_${escaped_target}_r)

endfunction ()
