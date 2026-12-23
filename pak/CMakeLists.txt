add_library(pak OBJECT)
add_library(pak::pak ALIAS pak)

target_compile_features(pak PUBLIC
    cxx_std_26
)

target_compile_options(pak PUBLIC -freflection)

pak_add_warnings(pak)

target_sources(pak
    PUBLIC FILE_SET HEADERS
    BASE_DIRS ..
    FILES

        impl/defines.hpp

    PUBLIC FILE_SET CXX_MODULES
    FILES

        pak.cpp

        byte.cpp

        const_error.cpp

        errors.cpp

        expected.cpp

        format.cpp

        io/append_writer.cpp
        io/at_most_reader.cpp
        io/file_common.cpp
        io/file_reader.cpp
        io/file_writer.cpp
        io/io.cpp
        io/iterator_writer.cpp
        io/range_reader.cpp
        io/reader.cpp
        io/writer.cpp

        packet/packet.cpp
        packet/collect.cpp
        packet/core.cpp
        packet/subpacket.cpp

        types/array_common.cpp
        types/basic_enum.cpp
        types/boolean.cpp
        types/core.cpp
        types/integer.cpp
        types/fixed_size_array.cpp
        types/floating.cpp
        types/leb128.cpp
        types/paired.cpp
        types/prefixed_array.cpp
        types/prefixed_optional.cpp
        types/prefixed_string.cpp
        types/raw_byte.cpp
        types/string_common.cpp
        types/terminated_string.cpp
        types/types.cpp
        types/unbounded_array.cpp
        types/unbounded_optional.cpp
        types/unsanitized_prefixed_string.cpp
        types/unsanitized_terminated_string.cpp

        utf.cpp

        variant.cpp

        zstring.cpp

        impl/concepts.cpp
        impl/compare.cpp
        impl/meta.cpp
        impl/recursive_union.cpp
)

if (${PAK_INSTALL})

    include(GNUInstallDirs)
    include(CMakePackageConfigHelpers)

    install(TARGETS pak
        EXPORT pak_targets

        FILE_SET CXX_MODULES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/pak

        FILE_SET HEADERS

        COMPONENT Development
    )

    install(EXPORT pak_targets
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/pak

        NAMESPACE pak::

        FILE pak-config.cmake

        COMPONENT Development
    )

    write_basic_package_version_file(
        ${CMAKE_CURRENT_BINARY_DIR}/pak-config-version.cmake

        COMPATIBILITY ExactVersion
    )

    install(
        FILES ${CMAKE_CURRENT_BINARY_DIR}/pak-config-version.cmake

        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/pak
    )

    install(PACKAGE_INFO pak
        EXPORT pak_targets

        CXX_MODULES_DIRECTORY modules

        COMPONENT Development

        LICENSE ISC
    )

    install(
        FILES ../LICENSE ../README.md

        TYPE DOC

        COMPONENT Documentation
    )

endif ()
