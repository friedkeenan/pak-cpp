export module pak:format;

import :byte;
import :const_error;
import :errors;
import :expected;
import :packet.core;
import :variant;

import :impl.meta;

namespace pak {

    namespace impl {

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
                "Provided character type does not have a known format-specifier end",

                {char_type}
            );
        }

        template<typename ParseCtx>
        constexpr auto check_empty_format_specifier(ParseCtx &ctx) -> ParseCtx::iterator {
            static constexpr auto SpecifierEnd = [:
                pak::impl::format_specifier_end(^^typename ParseCtx::char_type)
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

        template<typename T, typename CharT>
        constexpr auto prepare_empty_debug(std::formatter<T, CharT> &fmt) -> void {
            auto empty_ctx = std::basic_format_parse_context(std::basic_string_view<CharT>());

            fmt.parse(empty_ctx);

            /* This will cause e.g. strings to format as quoted. */
            if constexpr (requires { fmt.set_debug_format(); }) {
                fmt.set_debug_format();
            }
        }

        template<typename T, const char *Identifier, std::meta::info... Subobjects>
        struct basic_formatter {
            static constexpr std::string_view _identifier = Identifier;

            template<typename ParseCtx>
            static constexpr auto parse(ParseCtx &ctx) -> ParseCtx::iterator {
                return impl::check_empty_format_specifier(ctx);
            }

            template<typename FmtCtx>
            static constexpr auto format(const T &object, FmtCtx &ctx) -> FmtCtx::iterator {
                auto it = std::ranges::copy(_identifier, ctx.out()).out;

                *it = '{';
                ++it;

                if constexpr (sizeof...(Subobjects) > 0) {
                    template for (constexpr auto Index : std::views::indices(sizeof...(Subobjects) - 1)) {
                        if constexpr (not is_base(Subobjects...[Index])) {
                            *it = '.';
                            ++it;

                            it = std::ranges::copy(identifier_of(Subobjects...[Index]), std::move(it)).out;

                            *it = '=';
                            ++it;
                        }

                        std::formatter<typename[: type_of(Subobjects...[Index]) :]> fmt;

                        impl::prepare_empty_debug(fmt);

                        ctx.advance_to(std::move(it));

                        it = fmt.format(object.[: Subobjects...[Index] :], ctx);

                        *it = ',';
                        ++it;

                        *it = ' ';
                        ++it;
                    }

                    static constexpr auto FinalSubobject = Subobjects...[sizeof...(Subobjects) - 1];

                    if constexpr (not is_base(FinalSubobject)) {
                        *it = '.';
                        ++it;

                        it = std::ranges::copy(identifier_of(FinalSubobject), std::move(it)).out;

                        *it = '=';
                        ++it;
                    }

                    std::formatter<typename[: type_of(FinalSubobject) :]> fmt;

                    impl::prepare_empty_debug(fmt);

                    ctx.advance_to(std::move(it));

                    it = fmt.format(object.[: FinalSubobject :], ctx);
                }

                *it = '}';
                ++it;

                return it;
            }
        };

        consteval auto has_formattable_type(const std::meta::info entity) -> bool {
            return impl::satisfies(^^std::formattable, {
                type_of(entity),
                ^^char
            });
        }

    }

    export template<typename T>
    requires (
        has_identifier(^^T)

        /* NOTE: This excludes union types. */
        and is_class_type(^^T)

        and std::ranges::all_of(
            subobjects_of(^^T, std::meta::access_context::unchecked()),
            impl::has_formattable_type
        )

        and std::ranges::all_of(
            nonstatic_data_members_of(^^T, std::meta::access_context::unchecked()),
            std::meta::has_identifier
        )
    )
    struct basic_formatter {
        using _underlying_t = [:
            []() {
                auto args = std::vector{^^T, std::meta::reflect_constant_string(identifier_of(^^T))};

                for (const auto subobject : subobjects_of(^^T, std::meta::access_context::unchecked())) {
                    args.push_back(std::meta::reflect_constant(subobject));
                }

                return substitute(^^impl::basic_formatter, args);
            }()
        :];

        [[no_unique_address]] _underlying_t _underlying;

        template<typename ParseCtx>
        constexpr auto parse(this basic_formatter &self, ParseCtx &ctx) -> ParseCtx::iterator {
            return self._underlying.parse(ctx);
        }

        template<typename FmtCtx>
        constexpr auto format(this const basic_formatter &self, const T &object, FmtCtx &ctx) -> FmtCtx::iterator {
            return self._underlying.format(object, ctx);
        }
    };

}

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

template<typename Definition>
requires (
    has_identifier(^^Definition)

    and std::ranges::all_of(
        pak::packet<Definition>::nonstatic_members(),
        pak::impl::has_formattable_type
    )
)
struct std::formatter<pak::packet<Definition>> {
    using _underlying_t = [:
        []() {
            auto args = std::vector{
                ^^pak::packet<Definition>,

                std::meta::reflect_constant_string(
                    identifier_of(^^Definition)
                )
            };

            for (const auto member : pak::packet<Definition>::nonstatic_members()) {
                args.push_back(std::meta::reflect_constant(member));
            }

            return substitute(^^pak::impl::basic_formatter, args);
        }()
    :];

    [[no_unique_address]] _underlying_t _underlying;

    template<typename ParseCtx>
    constexpr auto parse(this formatter &self, ParseCtx &ctx) -> ParseCtx::iterator {
        return self._underlying.parse(ctx);
    }

    template<typename FmtCtx>
    constexpr auto format(this const formatter &self, const pak::packet<Definition> &packet, FmtCtx &ctx) -> FmtCtx::iterator {
        return self._underlying.format(packet, ctx);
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

    consteval auto closing_parenthesis(std::meta::info char_type) -> std::meta::info {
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

            pak::impl::prepare_empty_debug(fmt);

            return fmt.format(object, ctx);
        });

        auto it = ctx.out();

        *it = [: pak::impl::closing_parenthesis(^^CharT) :];
        ++it;

        return it;
    }
};

namespace pak::impl {

    consteval auto expected_value_format_prefix(std::meta::info char_type) -> std::meta::info {
        char_type = dealias(char_type);

        if (char_type == ^^char) {
            return std::meta::reflect_constant_string("pak::expected(");
        }

        if (char_type == ^^char8_t) {
            return std::meta::reflect_constant_string(u8"pak::expected(");
        }

        if (char_type == ^^char16_t) {
            return std::meta::reflect_constant_string(u"pak::expected(");
        }

        if (char_type == ^^char32_t) {
            return std::meta::reflect_constant_string(U"pak::expected(");
        }

        if (char_type == ^^wchar_t) {
            return std::meta::reflect_constant_string(L"pak::expected(");
        }

        pak::const_error(
            "Provided character type is not able to format a 'pak::expected'",

            {char_type}
        );
    }

    consteval auto expected_error_format_prefix(std::meta::info char_type) -> std::meta::info {
        char_type = dealias(char_type);

        if (char_type == ^^char) {
            return std::meta::reflect_constant_string("pak::expected(std::unexpected(");
        }

        if (char_type == ^^char8_t) {
            return std::meta::reflect_constant_string(u8"pak::expected(std::unexpected(");
        }

        if (char_type == ^^char16_t) {
            return std::meta::reflect_constant_string(u"pak::expected(std::unexpected(");
        }

        if (char_type == ^^char32_t) {
            return std::meta::reflect_constant_string(U"pak::expected(std::unexpected(");
        }

        if (char_type == ^^wchar_t) {
            return std::meta::reflect_constant_string(L"pak::expected(std::unexpected(");
        }

        pak::const_error(
            "Provided character type is not able to format a 'pak::expected'",

            {char_type}
        );
    }

}

template<typename Value, typename... Errors, typename CharT>
requires (
    (
        is_void_type(^^Value)

        or std::formattable<Value, CharT>
    )

    and (std::formattable<std::remove_cvref_t<Errors>, CharT> and ...)
)
struct std::formatter<pak::expected<Value, Errors...>, CharT> {
    template<typename ParseCtx>
    static constexpr auto parse(ParseCtx &ctx) -> ParseCtx::iterator {
        return pak::impl::check_empty_format_specifier(ctx);
    }

    template<typename FmtCtx>
    static constexpr auto format(const pak::expected<Value, Errors...> &value, FmtCtx &ctx) -> FmtCtx::iterator {
        if (value.has_value()) {
            static constexpr auto Prefix = std::basic_string_view<CharT>([:
                pak::impl::expected_value_format_prefix(^^CharT)
            :]);

            ctx.advance_to(
                std::ranges::copy(Prefix, ctx.out()).out
            );

            if constexpr (not is_void_type(^^Value)) {
                std::formatter<std::remove_cvref_t<Value>, CharT> fmt;

                pak::impl::prepare_empty_debug(fmt);

                fmt.format(*value, ctx);
            }
        } else {
            static constexpr auto Prefix = std::basic_string_view<CharT>([:
                pak::impl::expected_error_format_prefix(^^CharT)
            :]);

            ctx.advance_to(
                std::ranges::copy(Prefix, ctx.out()).out
            );

            value.error_unchecked().maybe_visit([&]<typename E>(E &error) {
                std::formatter<std::remove_cvref_t<E>, CharT> fmt;

                pak::impl::prepare_empty_debug(fmt);

                fmt.format(error, ctx);
            });

            auto it = ctx.out();

            *it = [: pak::impl::closing_parenthesis(^^CharT) :];
            ++it;

            ctx.advance_to(std::move(it));
        }

        auto it = ctx.out();

        *it = [: pak::impl::closing_parenthesis(^^CharT) :];
        ++it;

        return it;
    }
};

/*
    Every error in this library is able to be
    formatted according to a 'pak::basic_formatter'.
*/
template<typename T>
requires (has_parent(^^T) and parent_of(^^T) == ^^pak::error)
struct std::formatter<T> : pak::basic_formatter<T> {};
