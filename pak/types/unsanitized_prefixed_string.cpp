export module pak:types.unsanitized_prefixed_string;

import std;

import :const_error;
import :io.reader;
import :io.writer;
import :types.core;
import :types.string_common;

import :impl.meta;

namespace pak::unsanitized {

    namespace types {

        export template<int CodeUnitWidth, std::endian Endian, pak::data_type Prefix>
        requires (
            pak::impl::is_valid_code_unit_width(CodeUnitWidth)

            and (Endian == std::endian::little or Endian == std::endian::big)

            and pak::impl::is_integer_type(^^typename Prefix::value_type)
        )
        struct prefixed_string : pak::data_type_interface<prefixed_string<CodeUnitWidth, Endian, Prefix>> {
            using value_type = [: pak::impl::string_for_width(CodeUnitWidth) :];

            using _array_t = pak::types::prefixed_array<
                typename[: pak::impl::code_unit_data_type_for(CodeUnitWidth, Endian).type_of() :],
                Prefix,

                value_type
            >;

            [[no_unique_address]] _array_t _array;

            consteval explicit prefixed_string(const Prefix &prefix)
            :
                _array(
                    [: pak::impl::code_unit_data_type_for(CodeUnitWidth, Endian).constant() :],
                    prefix
                )
            {}

            constexpr auto prefix(this const prefixed_string &self) -> const Prefix & {
                return self._array.prefix();
            }

            template<pak::reader R>
            constexpr auto unpack_impl(this const prefixed_string &self, R &reader) -> auto {
                return self._array.unpack(reader);
            }

            template<pak::writer W>
            constexpr auto pack_impl(this const prefixed_string &self, W &writer, const value_type &value) -> auto {
                return self._array.pack(writer, value);
            }
        };

    }

    namespace impl {

        consteval auto prefixed_string(
            const pak::proto_type prefix,
            const int             bit_width,
            const std::endian     endian
        ) -> pak::proto_type {
            if (not pak::impl::is_integer_type(prefix.value_type())) {
                pak::const_error(
                    "Provided string prefix does not have a non-bool integer value type",

                    {prefix.constant()}
                );
            }

            if (not pak::impl::is_valid_code_unit_width(bit_width)) {
                pak::const_error(
                    "Provided code unit width is unsuitable for a string",

                    {std::meta::reflect_constant(bit_width)}
                );
            }

            if (endian != std::endian::little and endian != std::endian::big) {
                pak::const_error(
                    "Provided code unit endianness is neither little nor big",

                    {std::meta::reflect_constant(endian)}
                );
            }

            const auto string_type = substitute(^^types::prefixed_string, {
                std::meta::reflect_constant(bit_width),
                std::meta::reflect_constant(endian),
                prefix.type_of()
            });

            return pak::proto_type::construct(string_type, {
                prefix.constant()
            });
        }

    }

    export consteval auto prefixed_u8string(
        const pak::proto_type prefix,
        const std::endian     endian = std::endian::little
    ) -> pak::proto_type {
        return impl::prefixed_string(prefix, 8, endian);
    }

    export consteval auto prefixed_u16string(
        const pak::proto_type prefix,
        const std::endian     endian = std::endian::little
    ) -> pak::proto_type {
        return impl::prefixed_string(prefix, 16, endian);
    }

    export consteval auto prefixed_u32string(
        const pak::proto_type prefix,
        const std::endian     endian = std::endian::little
    ) -> pak::proto_type {
        return impl::prefixed_string(prefix, 32, endian);
    }

}
