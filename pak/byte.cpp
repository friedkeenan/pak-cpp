export module pak:byte;

import std;

namespace pak {

    /*
        The 'std::byte' type is allowed to
        alias any other type, which may lead
        to unoptimal codegen in certain cases,
        when we don't really need it to alias
        in the first place for data serialization.

        And so we use our own 'pak::byte'
        instead, which has the same properties
        except for the ability to alias.

        Additionally, 'pak::byte' has an invariant
        that it will only ever hold an 8-bit value,
        explained in the static assert message below.

        TODO: Use 'unsigned _BitInt(8)' eventually.

        When changing to a '_BitInt', we should
        go through and change where we depend on
        the bit width of a 'pak::byte'. It's
        important to remember that the bit width
        of a type is different than its bit size.
    */
    export enum class byte : unsigned char {};

    #if not defined(PAK_ALLOW_NON_8_BIT_BYTE_STORAGE) or not PAK_ALLOW_NON_8_BIT_BYTE_STORAGE

    static_assert(
        /*
            NOTE: Theoretically a byte could
            have padding bits which do not
            affect the actual value of the
            byte, however an 'unsigned char'
            must have at least 8 value bits,
            so if the total number of storage
            bits is also 8, then there are
            zero padding bits in the byte.
        */
        bit_size_of(^^pak::byte) == 8,

        "Pak only supports byte values which "
        "are semantically mere 8-bit values. "

        "A platform's byte type may have the "
        "*capacity* to hold more than 8 bits, "
        "but a byte's value shall always be "
        "treated as being an 8-bit value, and "
        "shall not ever *in fact* exceed 8 bits. "

        "Understanding that invariant, one may "
        "disable this static assert by defining "
        "'PAK_ALLOW_NON_8_BIT_BYTE_STORAGE' to 1."
    );

    #endif

    export template<std::integral Integer>
    constexpr auto to_integer(const pak::byte value) noexcept -> Integer {
        return static_cast<Integer>(value);
    }

    export template<std::integral Integer>
    constexpr auto operator <<(const pak::byte lhs, const Integer rhs) noexcept -> pak::byte {
        return static_cast<pak::byte>(
            static_cast<unsigned int>(lhs) << rhs
        );
    }

    export template<std::integral Integer>
    constexpr auto operator <<=(pak::byte &lhs, const Integer rhs) noexcept -> pak::byte & {
        lhs = (lhs << rhs);

        return lhs;
    }

    export template<std::integral Integer>
    constexpr auto operator >>(const pak::byte lhs, const Integer rhs) noexcept -> pak::byte {
        return static_cast<pak::byte>(
            static_cast<unsigned int>(lhs) >> rhs
        );
    }

    export template<std::integral Integer>
    constexpr auto operator >>=(pak::byte &lhs, const Integer rhs) noexcept -> pak::byte & {
        lhs = (lhs >> rhs);

        return lhs;
    }

    export constexpr auto operator |(const pak::byte lhs, const pak::byte rhs) noexcept -> pak::byte {
        return static_cast<pak::byte>(
            static_cast<unsigned int>(lhs) | static_cast<unsigned int>(rhs)
        );
    }

    export constexpr auto operator |=(pak::byte &lhs, const pak::byte rhs) noexcept -> pak::byte & {
        lhs = (lhs | rhs);

        return lhs;
    }

    export constexpr auto operator &(const pak::byte lhs, const pak::byte rhs) noexcept -> pak::byte {
        return static_cast<pak::byte>(
            static_cast<unsigned int>(lhs) & static_cast<unsigned int>(rhs)
        );
    }

    export constexpr auto operator &=(pak::byte &lhs, const pak::byte rhs) noexcept -> pak::byte & {
        lhs = (lhs & rhs);

        return lhs;
    }

    export constexpr auto operator ^(const pak::byte lhs, const pak::byte rhs) noexcept -> pak::byte {
        return static_cast<pak::byte>(
            static_cast<unsigned int>(lhs) ^ static_cast<unsigned int>(rhs)
        );
    }

    export constexpr auto operator ^=(pak::byte &lhs, const pak::byte rhs) noexcept -> pak::byte & {
        lhs = (lhs ^ rhs);

        return lhs;
    }

    export constexpr auto operator ~(const pak::byte value) noexcept -> pak::byte {
        return static_cast<pak::byte>(
            ~static_cast<unsigned int>(value)
        );
    }

    export template<typename T>
    concept byte_range = std::ranges::input_range<T> and std::same_as<
        std::ranges::range_value_t<T>,

        pak::byte
    >;

    export template<typename T>
    concept byte_iterator = std::input_iterator<T> and std::same_as<
        std::iter_value_t<T>,

        pak::byte
    >;

}
