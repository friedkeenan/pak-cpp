export module pak:errors;

import std;

namespace pak::error {

    export struct file_open_failed {
        constexpr auto operator ==(const file_open_failed &) const -> bool = default;
    };

    /*
        An error indicating that a read operation
        only managed to read a certain number of bytes.
    */
    export struct partial_read {
        /* The number of bytes which were able to be read. */
        std::size_t num_bytes_read;

        constexpr auto operator ==(const partial_read &) const -> bool = default;
    };

    export struct partial_write {
        std::size_t num_bytes_written;

        constexpr auto operator ==(const partial_write &) const -> bool = default;
    };

    /*
        An error indicating that a supplied
        integer value was outside the value
        range for serializing the integer.
    */
    export struct exceeded_integer_range {
        int  bit_width;
        bool is_signed;

        constexpr auto operator ==(const exceeded_integer_range &) const -> bool = default;
    };

    export struct negative_size_requested {
        constexpr auto operator ==(const negative_size_requested &) const -> bool = default;
    };

    export struct array_exceeded_max_size {
        constexpr auto operator ==(const array_exceeded_max_size &) const -> bool = default;
    };

    export struct array_too_large_for_prefix {
        constexpr auto operator ==(const array_too_large_for_prefix &) const -> bool = default;
    };

    export struct underlying_value_exceeded_enum {
        constexpr auto operator ==(const underlying_value_exceeded_enum &) const -> bool = default;
    };

    export struct enum_exceeded_underlying_value {
        constexpr auto operator ==(const enum_exceeded_underlying_value &) const -> bool = default;
    };

    export struct invalid_utf_sequence {
        std::size_t position;

        constexpr auto operator ==(const invalid_utf_sequence &) const -> bool = default;
    };

    export struct no_available_subpacket {
        constexpr auto operator ==(const no_available_subpacket &) const -> bool = default;
    };

}
