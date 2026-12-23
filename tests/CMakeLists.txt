set(PAK_TESTS_DIR ${CMAKE_CURRENT_LIST_DIR} PARENT_SCOPE)

pak_test(byte)

pak_test(expected)

pak_test(format)

pak_test(io/append_writer)
pak_test(io/at_most_reader)
pak_test(io/file_reader)
pak_test(io/file_writer)
pak_test(io/iterator_writer)
pak_test(io/range_reader)

pak_test(packet/collect)
pak_test(packet/core)
pak_test(packet/subpacket)

pak_test(types/basic_enum)
pak_test(types/boolean)
pak_test(types/integer)
pak_test(types/fixed_size_array)
pak_test(types/floating)
pak_test(types/leb128)
pak_test(types/paired)
pak_test(types/prefixed_array)
pak_test(types/prefixed_optional)
pak_test(types/prefixed_string)
pak_test(types/proto_type)
pak_test(types/raw_byte)
pak_test(types/terminated_string)
pak_test(types/unbounded_array)
pak_test(types/unbounded_optional)
pak_test(types/unsanitized_prefixed_string)
pak_test(types/unsanitized_terminated_string)

pak_test(utf)

pak_test(variant)

pak_test(zstring)
