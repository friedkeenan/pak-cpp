export module pak:byte;

import std;

namespace pak {

    /*
        The 'std::byte' type is allowed to
        alias any other type, which may lead
        to unoptimal codegen in certain cases,
        when we don't really need it to alias
        in the first place for data marshaling.

        And so we use our own 'pak::byte'
        instead, which has the same properties
        except for the ability to alias.
    */
    export enum class byte : unsigned char {};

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

}
