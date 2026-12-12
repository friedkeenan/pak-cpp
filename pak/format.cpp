module pak:format;

import :byte;
import :const_error;
import :packet.core;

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
        auto it = ctx.out();

        it = std::ranges::copy(identifier_of(^^Definition), it).out;

        *it = '{';
        ++it;

        if constexpr (not packet.nonstatic_members().empty()) {
            template for (constexpr auto Index : std::views::indices(packet.nonstatic_members().size() - 1)) {
                constexpr auto Member = packet.nonstatic_members()[Index];

                *it = '.';
                ++it;

                it = std::ranges::copy(identifier_of(Member), it).out;

                *it = '=';
                ++it;

                ctx.advance_to(it);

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

            it = std::ranges::copy(identifier_of(FinalMember), it).out;

            *it = '=';
            ++it;

            ctx.advance_to(it);

            const auto &fmt = std::get<packet.nonstatic_members().size() - 1>(self._formatters);

            it = fmt.format(packet.[: FinalMember :], ctx);
        }

        *it = '}';
        ++it;

        return it;
    }
};
