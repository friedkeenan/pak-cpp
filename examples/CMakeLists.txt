if (${PAK_TESTS})

    find_program(PYTHON3 "python3")

endif ()

function (pak_example target)

    string(REPLACE "/" "_" escaped_target ${target})

    add_executable(${escaped_target}_example ${target}.cpp)

    target_link_libraries(${escaped_target}_example pak::pak)

    pak_add_warnings(${escaped_target}_example)

    set_target_properties(${escaped_target}_example PROPERTIES
        OUTPUT_NAME ${target}
    )

    if (${PAK_TESTS})

        # We test the output of the example
        # against predefined expected output.
        add_test(NAME examples/${target}
            COMMAND ${PYTHON3} ${PAK_TESTS_DIR}/examples/test_example.py
                -b ${CMAKE_CURRENT_BINARY_DIR}/${target}
                -o ${PAK_TESTS_DIR}/examples/${target}.txt
        )

    endif ()

endfunction ()

pak_example(const_error)

pak_example(io/reader)
pak_example(io/writer)
