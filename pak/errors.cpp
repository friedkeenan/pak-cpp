export module pak:errors;

import std;

namespace pak::error {

    /*
        An error indicating that
        opening a file failed.
    */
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

    /*
        An error indicating that a write operation
        only managed to write a certain numbeer of bytes.
    */
    export struct partial_write {
        /* The number of bytes which were able to be written. */
        std::size_t num_bytes_written;

        constexpr auto operator ==(const partial_write &) const -> bool = default;
    };

    /*
        An error indicating that a supplied
        integer value was outside the value
        range for serializing the integer.
    */
    export struct exceeded_integer_range {
        /* The bit width of the integer range. */
        int bit_width;

        /* Whether the integer range is signed or not. */
        bool is_signed;

        constexpr auto operator ==(const exceeded_integer_range &) const -> bool = default;
    };

    /*
        An error indicating that a negative
        value was requested to be used as a size.
    */
    export struct negative_size_requested {
        constexpr auto operator ==(const negative_size_requested &) const -> bool = default;
    };

    /*
        An error indicating that unpacking
        an array exceeded the maximum size
        for the corresponding container.
    */
    export struct array_exceeded_max_size {
        constexpr auto operator ==(const array_exceeded_max_size &) const -> bool = default;
    };

    /*
        An error indicating that the size
        of a provided array value exceeded
        the bounds of the specified size prefix.
    */
    export struct array_size_exceeded_prefix {
        constexpr auto operator ==(const array_size_exceeded_prefix &) const -> bool = default;
    };

    /*
        An error indicating that the unpacked
        underlying value of an enum exceeded
        the bounds of the actual enum type.
    */
    export struct underlying_value_exceeded_enum {
        constexpr auto operator ==(const underlying_value_exceeded_enum &) const -> bool = default;
    };

    /*
        An error indicating that a provided
        enum value exceeded the bounds of
        the specified underlying type.
    */
    export struct enum_exceeded_underlying_value {
        constexpr auto operator ==(const enum_exceeded_underlying_value &) const -> bool = default;
    };

    /*
        An error indicating that a sequence of
        code points do not form a valid UTF sequence.
    */
    export struct invalid_utf_sequence {
        /*
            The position within the sequence of
            code points that made the sequence invalid.
        */
        std::size_t position;

        constexpr auto operator ==(const invalid_utf_sequence &) const -> bool = default;
    };

    /*
        An error indicating that there was
        no available subpacket to pick out
        of the provided set of subpackets.
    */
    export struct no_available_subpacket {
        constexpr auto operator ==(const no_available_subpacket &) const -> bool = default;
    };

}
