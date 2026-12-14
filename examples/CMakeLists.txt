function (pak_example target)

    string(REPLACE "/" "_" escaped_target ${target})

    cmake_path(GET target PARENT_PATH example_directory)

    add_executable(${escaped_target}_example ${target}.cpp)

    target_link_libraries(${escaped_target}_example pak::pak)

    pak_add_warnings(${escaped_target}_example)

    set_target_properties(${escaped_target}_example PROPERTIES
        OUTPUT_NAME ${target}
    )

endfunction ()

pak_example(io/reader)
pak_example(io/writer)
