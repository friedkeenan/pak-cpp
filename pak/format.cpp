module pak:format;

import :byte;
import :const_error;
import :packet.core;
import :variant;

namespace pak::impl {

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

    template<typename FmtCtx>
    constexpr auto format_hex_prefix(FmtCtx &ctx) -> FmtCtx::iterator {
        auto it = ctx.out();

        if constexpr (std::same_as<typename FmtCtx::char_type, char>) {
            *it = '0';
        } else if constexpr (std::same_as<typename FmtCtx::char_type, char8_t>) {
            *it = u8'0';
        } else if constexpr (std::same_as<typename FmtCtx::char_type, char16_t>) {
            *it = u'0';
        } else if constexpr (std::same_as<typename FmtCtx::char_type, char32_t>) {
            *it = U'0';
        } else if constexpr (std::same_as<typename FmtCtx::char_type, wchar_t>) {
            *it = L'0';
        } else {
            static_assert(false, "Provided character type is not able to format a 'pak::byte'");
        }

        ++it;

        if constexpr (std::same_as<typename FmtCtx::char_type, char>) {
            *it = 'x';
        } else if constexpr (std::same_as<typename FmtCtx::char_type, char8_t>) {
            *it = u8'x';
        } else if constexpr (std::same_as<typename FmtCtx::char_type, char16_t>) {
            *it = u'x';
        } else if constexpr (std::same_as<typename FmtCtx::char_type, char32_t>) {
            *it = U'x';
        } else if constexpr (std::same_as<typename FmtCtx::char_type, wchar_t>) {
            *it = L'x';
        }

        ++it;

        return it;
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

    template<typename FmtCtx>
    constexpr auto check_empty_format_specifier(FmtCtx &ctx) -> FmtCtx::iterator {
        static constexpr auto SpecifierEnd = [:
            pak::impl::format_specifier_end(^^typename FmtCtx::char_type)
        :];

        auto it = ctx.begin();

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

            NOTE: I've seen others simply returning
            'ctx.begin()' when the format specifier
            is to be empty, which does appear to
            result in 'std::format' throwing its own
            exception when a non-empty specifier is used.

            However, I think doing that would
            violate the named requirements for
            'BasicFormatter', which requires
            that the call to the 'parse' method
            throws a 'std::format_error' exception
            unless the whole range is parsed
            (or a '}' character is reached).

            A 'std::formatter' could be used
            in such a way that the 'parse'
            result is not checked by the
            surrounding format machinery,
            and is instead just called by
            the user, which still ought to
            throw a 'std::format_error'.
        */
        #if defined(__cpp_exceptions)

        if (it == ctx.end()) {
            return it;
        }

        if (*it == SpecifierEnd) {
            return it;
        }

        throw std::format_error("A non-empty format specifier was provided");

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

}

template<typename CharT>
struct std::formatter<pak::byte, CharT> {
    std::formatter<std::underlying_type_t<pak::byte>, CharT> _underlying;

    template<typename ParseCtx>
    constexpr auto parse(this formatter &self, ParseCtx &ctx) -> ParseCtx::iterator {
        auto hex_ctx = ParseCtx([:
            pak::impl::upper_hex_format_specifier(^^CharT)
        :]);

        self._underlying.parse(hex_ctx);

        return pak::impl::check_empty_format_specifier(ctx);
    }

    template<typename FmtCtx>
    constexpr auto format(this const formatter &self, const pak::byte value, FmtCtx &ctx) -> FmtCtx::iterator {
        ctx.advance_to(pak::impl::format_hex_prefix(ctx));

        const auto underlying = std::to_underlying(value);

        return self._underlying.format(
            underlying,
            ctx
        );
    }
};

namespace pak::impl {

    consteval auto has_formattable_value_type(const pak::proto_type data_type) -> bool {
        return pak::impl::satisfies(^^std::formattable, {
            data_type.value_type(),
            ^^char
        });
    }

}

template<typename Definition>
requires (
    has_identifier(^^Definition)

    and std::ranges::all_of(
        pak::packet<Definition>::data_types(),
        pak::impl::has_formattable_value_type
    )
)
struct std::formatter<pak::packet<Definition>, char> {
    using _formatters_t = [:
        []() {
            return substitute(
                ^^std::tuple,

                pak::packet<Definition>::data_types()
                    | std::views::transform([](auto data_type) {
                        return substitute(^^std::formatter, {data_type.value_type()});
                    })
            );
        }()
    :];

    _formatters_t _formatters;

    template<typename ParseCtx>
    constexpr auto parse(this formatter &self, ParseCtx &ctx) -> ParseCtx::iterator {
        template for (auto &fmt : self._formatters) {
            auto empty_ctx = ParseCtx(std::string_view());

            fmt.parse(empty_ctx);
        }

        return pak::impl::check_empty_format_specifier(ctx);
    }

    template<typename FmtCtx>
    constexpr auto format(this const formatter &self, const pak::packet<Definition> &packet, FmtCtx &ctx) -> FmtCtx::iterator {
        auto it = std::ranges::copy(identifier_of(^^Definition), ctx.out()).out;

        *it = '{';
        ++it;

        if constexpr (not packet.nonstatic_members().empty()) {
            template for (constexpr auto Index : std::views::indices(packet.nonstatic_members().size() - 1)) {
                constexpr auto Member = packet.nonstatic_members()[Index];

                *it = '.';
                ++it;

                it = std::ranges::copy(identifier_of(Member), std::move(it)).out;

                *it = '=';
                ++it;

                ctx.advance_to(std::move(it));

                const auto &fmt = std::get<Index>(self._formatters);

                it = fmt.format(packet.[: Member :], ctx);

                *it = ',';
                ++it;

                *it = ' ';
                ++it;
            }

            static constexpr auto FinalMember = packet.nonstatic_members().back();

            *it = '.';
            ++it;

            it = std::ranges::copy(identifier_of(FinalMember), std::move(it)).out;

            *it = '=';
            ++it;

            ctx.advance_to(std::move(it));

            const auto &fmt = std::get<packet.nonstatic_members().size() - 1>(self._formatters);

            it = fmt.format(packet.[: FinalMember :], ctx);
        }

        *it = '}';
        ++it;

        return it;
    }
};

namespace pak::impl {

    consteval auto variant_format_prefix(std::meta::info char_type) -> std::meta::info {
        char_type = dealias(char_type);

        if (char_type == ^^char) {
            return std::meta::reflect_constant_string("pak::variant(");
        }

        if (char_type == ^^char8_t) {
            return std::meta::reflect_constant_string(u8"pak::variant(");
        }

        if (char_type == ^^char16_t) {
            return std::meta::reflect_constant_string(u"pak::variant(");
        }

        if (char_type == ^^char32_t) {
            return std::meta::reflect_constant_string(U"pak::variant(");
        }

        if (char_type == ^^wchar_t) {
            return std::meta::reflect_constant_string(L"pak::variant(");
        }

        pak::const_error(
            "Provided character type is not able to format a 'pak::variant'",

            {char_type}
        );
    }

    consteval auto variant_format_suffix(std::meta::info char_type) -> std::meta::info {
        char_type = dealias(char_type);

        if (char_type == ^^char) {
            return std::meta::reflect_constant(')');
        }

        if (char_type == ^^char8_t) {
            return std::meta::reflect_constant(u8')');
        }

        if (char_type == ^^char16_t) {
            return std::meta::reflect_constant(u')');
        }

        if (char_type == ^^char32_t) {
            return std::meta::reflect_constant(U')');
        }

        if (char_type == ^^wchar_t) {
            return std::meta::reflect_constant(L')');
        }

        pak::const_error(
            "Provided character type is not able to format a 'pak::variant'",

            {char_type}
        );
    }

}

template<typename... Types, typename CharT>
requires (std::formattable<std::remove_cvref_t<Types>, CharT> and ...)
struct std::formatter<pak::variant<Types...>, CharT> {
    template<typename ParseCtx>
    static constexpr auto parse(ParseCtx &ctx) -> ParseCtx::iterator {
        return pak::impl::check_empty_format_specifier(ctx);
    }

    template<typename FmtCtx>
    static constexpr auto format(const pak::variant<Types...> &value, FmtCtx &ctx) -> FmtCtx::iterator {
        static constexpr auto Prefix = std::basic_string_view<CharT>([:
            pak::impl::variant_format_prefix(^^CharT)
        :]);

        ctx.advance_to(
            std::ranges::copy(Prefix, ctx.out()).out
        );

        value.maybe_visit([&]<typename T>(T &object) {
            std::formatter<std::remove_cvref_t<T>, CharT> fmt;

            auto empty_ctx = std::basic_format_parse_context(std::basic_string_view<CharT>());
            fmt.parse(empty_ctx);

            return fmt.format(object, ctx);
        });

        auto it = ctx.out();

        *it = [: pak::impl::variant_format_suffix(^^CharT) :];
        ++it;

        return it;
    }
};
