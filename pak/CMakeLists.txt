add_library(pak)
add_library(pak::pak ALIAS pak)

target_compile_features(pak PUBLIC
    cxx_std_26
)

target_compile_options(pak PUBLIC -freflection)

set_target_properties(pak PROPERTIES
    CXX_MODULE_STD ON
)

pak_add_warnings(pak)

target_sources(pak
    PRIVATE FILE_SET HEADERS
    BASE_DIRS ..
    FILES

        defines.hpp

    PUBLIC FILE_SET CXX_MODULES
    FILES

        pak.cpp

        byte.cpp

        const_error.cpp

        errors.cpp

        expected.cpp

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
