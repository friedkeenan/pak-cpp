cmake_minimum_required(VERSION 4.5)

project(pak-cpp VERSION 0.1.0 LANGUAGES CXX)

if (${PROJECT_IS_TOP_LEVEL} AND NOT DEFINED CMAKE_COLOR_DIAGNOSTICS)

    set(CMAKE_COLOR_DIAGNOSTICS ON)

endif ()

option(PAK_TESTS    "Generate the tests target."    ${PROJECT_IS_TOP_LEVEL})
option(PAK_EXAMPLES "Generate the example targets." ${PROJECT_IS_TOP_LEVEL})
option(PAK_INSTALL  "Generate the install target."  ${PROJECT_IS_TOP_LEVEL})

function (pak_add_warnings target)

    target_compile_options(${target} PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion

        -Werror
    )

endfunction ()

add_subdirectory(pak)

if (${PAK_TESTS})

    # NOTE: It's important for this to
    # be included at the top-level, so
    # that we can call 'ctest' from the
    # top level of the build directory.
    include(CTest)

    add_subdirectory(pak_test)

    add_subdirectory(tests)

endif ()

if (${PAK_EXAMPLES})

    add_subdirectory(examples)

endif ()
