module;

#include <pak/defines.hpp>

export module pak:zstring;

import std;

import :const_error;

namespace pak {

    export struct unsafe_length_t {};

    export constexpr inline auto unsafe_length = pak::unsafe_length_t{};

    /*
        TODO: Consider if this still makes sense with
        'std::cstring_view' if that gets standardized (P3655).
    */
    export struct zstring {
        const char *_str;

        template<std::convertible_to<const char *> Other>
        consteval explicit(false) zstring(Other &&other) {
            const char *str = std::forward<Other>(other);

            /*
                NOTE: Every string literal must end with a null character.
            */
            if (not std::is_string_literal(str)) {
                pak::const_error(
                    "Provided character pointer is not a string literal. "
                    "Use the 'pak::unsafe_length' constructor if you know "
                    "that the pointer is null-terminated",

                    {}
                );
            }

            this->_str = str;
        }

        /*
            NOTE: Character arrays stored on the
            stack are not string literal objects.
        */
        template<std::size_t N>
        consteval explicit(false) zstring(const char (&str)[N]) {
            for (const auto c : str) {
                if (c == '\0') {
                    this->_str = str;

                    return;
                }
            }

            pak::const_error(
                "Provided character array does not have a null terminator",

                {std::meta::reflect_constant_array(str)}
            );
        }

        /*
            NOTE: A 'char' pointer will prefer the
            string literal overload to this one.
        */
        constexpr explicit(false) zstring(const std::string &str)
        :
            _str(str.c_str())
        {}

        explicit(false) zstring(std::nullptr_t) = delete("A 'pak::zstring' cannot hold a null pointer");

        constexpr zstring(pak::unsafe_length_t, const char *str)
            PAK_PRE(str != nullptr)
            /*
                NOTE: We cannot test whether the
                string has a null terminator, since
                we could go past the bounds of the
                backing data, and thus introduce UB.
            */
        :
            _str(str)
        {}

        constexpr auto c_str(this const zstring self) -> const char * {
            return self._str;
        }

        constexpr explicit(false) operator std::string_view(this const zstring self) {
            return std::string_view(self._str);
        }
    };

}
