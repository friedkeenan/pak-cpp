export module pak:byte;

import std;

import :const_error;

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

    namespace impl {

        consteval auto upper_hex_format_specifier(std::meta::info char_type) -> std::meta::info {
            char_type = dealias(char_type);

            if (char_type == ^^char) {
                return std::meta::reflect_constant_string("02X");
            }

            if (char_type == ^^char8_t) {
                return std::meta::reflect_constant_string(u8"02X");
            }

            if (char_type == ^^char16_t) {
                return std::meta::reflect_constant_string(u"02X");
            }

            if (char_type == ^^char32_t) {
                return std::meta::reflect_constant_string(U"02X");
            }

            if (char_type == ^^wchar_t) {
                return std::meta::reflect_constant_string(L"02X");
            }

            pak::const_error(
                "Provided character type is not able to format a 'pak::byte'",

                {char_type}
            );
        }

        consteval auto format_specifier_end(std::meta::info char_type) -> std::meta::info {
            char_type = dealias(char_type);

            if (char_type == ^^char) {
                return std::meta::reflect_constant('}');
            }

            if (char_type == ^^char8_t) {
                return std::meta::reflect_constant(u8'}');
            }

            if (char_type == ^^char16_t) {
                return std::meta::reflect_constant(u'}');
            }

            if (char_type == ^^char32_t) {
                return std::meta::reflect_constant(U'}');
            }

            if (char_type == ^^wchar_t) {
                return std::meta::reflect_constant(L'}');
            }

            pak::const_error(
                "Provided character type is not able to format a 'pak::byte'",

                {char_type}
            );
        }

    }

}

template<typename CharT>
struct std::formatter<pak::byte, CharT> : std::formatter<std::underlying_type_t<pak::byte>, CharT> {
    using _parent = std::formatter<std::underlying_type_t<pak::byte>, CharT>;

    template<typename ParseCtx>
    constexpr auto parse(this formatter &self, ParseCtx &ctx) -> ParseCtx::iterator {
        auto hex_ctx = ParseCtx([:
            pak::impl::upper_hex_format_specifier(^^CharT)
        :]);

        static_cast<_parent &>(self).parse(hex_ctx);

        auto it = ctx.begin();

        static constexpr auto SpecifierEnd = [:
            pak::impl::format_specifier_end(^^CharT)
        :];

        /*
            In the case of an invalid format
            specifier, this method is supposed
            to throw a 'std::format_error' exception.

            We can do this when exceptions are
            enabled, but when exceptions are
            disabled we instead just move past
            the format specifier and accept
            it without issue, since I'm unaware
            of how we could signal an error
            here without throwing an exception
            and without aborting, which is not
            acceptable for this library to do.
        */
        #if defined(__cpp_exceptions)

        if (it == ctx.end()) {
            return it;
        }

        if (*it == SpecifierEnd) {
            return it;
        }

        throw std::format_error("No format specifier may be used to format a 'pak::byte'");

        #else

        while (it != ctx.end()) {
            if (*it == SpecifierEnd) {
                break;
            }

            ++it;
        }

        return it;

        #endif
    }

    template<typename FmtCtx>
    constexpr auto format(this const formatter &self, const pak::byte value, FmtCtx &ctx) -> FmtCtx::iterator {
        const auto underlying = std::to_underlying(value);

        return static_cast<const _parent &>(self).format(
            underlying,
            ctx
        );
    }
};
