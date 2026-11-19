module pak:types.string_common;

import std;

import :const_error;
import :types.integer;

namespace pak::impl {

    consteval auto is_valid_code_unit_width(const int bit_width) -> bool {
        return (
            bit_width == 8

            or bit_width == 16

            or bit_width == 32
        );
    }

    consteval auto code_unit_for(const int bit_width) -> std::meta::info {
        if (bit_width == 8) {
            return ^^char8_t;
        }

        if (bit_width == 16) {
            return ^^char16_t;
        }

        if (bit_width == 32) {
            return ^^char32_t;
        }

        pak::const_error(
            "Provided code unit width is invalid",

            {std::meta::reflect_constant(bit_width)}
        );
    }

    consteval auto code_unit_data_type_for(const int bit_width, const std::endian endian) -> pak::proto_type {
        const auto integer_type = substitute(^^pak::types::integer, {
            impl::code_unit_for(bit_width),

            std::meta::reflect_constant(pak::types::integer_serialize_info{
                .endian    = endian,
                .bit_width = bit_width,
                .is_signed = false
            })
        });

        return pak::proto_type::construct(integer_type, {});
    }

    /*
        NOTE: GCC's std module exports 'std::basic_string'
        as a using declaration, which makes us unable to reflect it.

        This will likely be resolved by P4466.
    */
    template<typename T>
    using string_proxy = std::basic_string<T>;

    consteval auto string_for_width(const int bit_width) -> std::meta::info {
        return substitute(^^impl::string_proxy, {
            impl::code_unit_for(bit_width)
        });
    }

}
