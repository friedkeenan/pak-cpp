export module pak:utf;

import std;

import :errors;
import :expected;

namespace pak {

    export template<typename T, typename CharT>
    concept string_validator_for = (
        requires(const T &validator, const std::basic_string<CharT> &str) {
            { std::invoke(validator, str) } -> impl::void_expected;
        }

        and std::copyable<T>

        and is_structural_type(^^T)
    );

    namespace impl {

        constexpr auto is_surrogate_code_point(const char32_t code_point) -> bool {
            return code_point >= 0xD800 and code_point <= 0xDFFF;
        }

        constexpr auto is_high_surrogate(const char16_t code_unit) -> bool {
            return code_unit >= 0xD800 and code_unit <= 0xDBFF;
        }

        constexpr auto is_low_surrogate(const char16_t code_unit) -> bool {
            return code_unit >= 0xDC00 and code_unit <= 0xDFFF;
        }

        struct utf8_continuation_range {
            char8_t first = 0x80;
            char8_t last  = 0xBF;

            constexpr auto check_and_advance(this utf8_continuation_range &self, const char8_t code_unit) -> bool {
                const bool valid = (
                    code_unit >= self.first

                    and code_unit <= self.last
                );

                /*
                    Only the initial continuation
                    range can have an allowed interval
                    other than the default interval.
                */
                self = {};

                return valid;
            }
        };

        struct utf8_continuation_info {
            std::size_t remaining_units;

            impl::utf8_continuation_range range = {};

            static constexpr auto from_leading(const char8_t leading) -> utf8_continuation_info {
                if (leading >= 0xC2 and leading <= 0xDF) {
                    return utf8_continuation_info{
                        .remaining_units = 1
                    };
                }

                if (leading == 0xE0) {
                    return utf8_continuation_info{
                        .remaining_units = 2,

                        .range = {0xA0, 0xBF}
                    };
                }

                if (leading >= 0xE1 and leading <= 0xEC) {
                    return utf8_continuation_info{
                        .remaining_units = 2
                    };
                }

                if (leading == 0xED) {
                    return utf8_continuation_info{
                        .remaining_units = 2,

                        .range = {0x80, 0x9F}
                    };
                }

                if (leading >= 0xEE and leading <= 0xEF) {
                    return utf8_continuation_info{
                        .remaining_units = 2
                    };
                }

                if (leading == 0xF0) {
                    return utf8_continuation_info{
                        .remaining_units = 3,

                        .range = {0x90, 0xBF}
                    };
                }

                if (leading >= 0xF1 and leading <= 0xF3) {
                    return utf8_continuation_info{
                        .remaining_units = 3
                    };
                }

                if (leading == 0xF4) {
                    return utf8_continuation_info{
                        .remaining_units = 3,

                        .range = {0x80, 0x8F}
                    };
                }

                return utf8_continuation_info{
                    .remaining_units = 0,

                    .range = {}
                };
            }

            constexpr auto is_valid(this const utf8_continuation_info &self) -> bool {
                return self.remaining_units != 0;
            }
        };

    }

    export struct validate_utf_t {
        static constexpr auto operator ()(const std::u32string_view str) -> pak::expected<void, error::invalid_utf_sequence> {
            static constexpr auto MaxCodePoint = char32_t{0x10FFFF};

            for (const auto i : std::views::indices(str.size())) {
                const auto code_point = str[i];

                if (impl::is_surrogate_code_point(code_point) or code_point > MaxCodePoint) {
                    return std::unexpected(error::invalid_utf_sequence{
                        .position = i
                    });
                }
            }

            return {};
        }

        static constexpr auto operator ()(const std::u16string_view str) -> pak::expected<void, error::invalid_utf_sequence> {
            /* NOTE: A valid surrogate pair will always lead to a valid code point. */

            for (auto i = 0uz; i < str.size(); ++i) {
                const auto code_unit = str[i];

                if (impl::is_high_surrogate(code_unit)) {
                    if (i >= str.size() - 1 or not impl::is_low_surrogate(str[i + 1])) {
                        return std::unexpected(error::invalid_utf_sequence{
                            .position = i
                        });
                    }

                    /*
                        Two code units were just handled,
                        so manually increment the index.
                    */
                    ++i;

                    continue;
                }

                /* A prior high surrogate would have already handled this. */
                if (impl::is_low_surrogate(code_unit)) {
                    return std::unexpected(error::invalid_utf_sequence{
                        .position = i
                    });
                }
            }

            return {};
        }

        static constexpr auto operator ()(const std::u8string_view str) -> pak::expected<void, error::invalid_utf_sequence> {
            for (auto i = 0uz; i < str.size(); ++i) {
                const auto code_unit = str[i];

                if (code_unit <= 0x7F) {
                    continue;
                }

                auto info = impl::utf8_continuation_info::from_leading(code_unit);

                /* We use a saturating add to avoid a potential overflow. */
                const auto last_index = std::saturating_add(
                    i, info.remaining_units
                );

                if (not info.is_valid() or last_index >= str.size()) {
                    return std::unexpected(error::invalid_utf_sequence{
                        .position = i
                    });
                }

                for (const auto trailing_index : std::views::iota(i + 1, last_index + 1)) {
                    if (not info.range.check_and_advance(str[trailing_index])) {
                        return std::unexpected(error::invalid_utf_sequence{
                            .position = i
                        });
                    }
                }

                i += info.remaining_units;
            }

            return {};
        }
    };

    export constexpr inline auto validate_utf = pak::validate_utf_t{};

    export struct replace_invalid_utf_t {
        template<typename CharT>
        requires (
            std::same_as<CharT, char8_t>

            or std::same_as<CharT, char16_t>

            or std::same_as<CharT, char32_t>
        )
        static constexpr auto operator ()(std::basic_string<CharT> &str) -> void {
            std::size_t begin_index = 0;

            while (true) {
                const auto result = pak::validate_utf(
                    std::basic_string_view<CharT>(
                        str.begin() + begin_index, str.end()
                    )
                );

                if (result.has_value()) {
                    return;
                }

                const auto invalid_index = begin_index + result.error_unchecked()
                    .get_unchecked(pak::index<0>)
                    .position;

                /*
                    The replacement character can simply replace
                    a single code unit for both UTF-16 and UTF-32,
                    but for UTF-8 there needs to be space made.
                */
                if constexpr (std::same_as<CharT, char8_t>) {
                    static constexpr auto EncodedReplacement = std::array{
                        char8_t{0xEF},
                        char8_t{0xBF},
                        char8_t{0xBD}
                    };

                    /* Assign the first code unit, insert the rest. */
                    str[invalid_index] = EncodedReplacement.front();
                    str.insert_range(
                        str.begin() + invalid_index + 1,

                        std::ranges::subrange(
                            EncodedReplacement.begin() + 1,
                            EncodedReplacement.end()
                        )
                    );

                    begin_index = invalid_index + EncodedReplacement.size();
                } else {
                    str[invalid_index] = CharT{0xFFFD};

                    begin_index = invalid_index + 1;
                }
            }
        }
    };

    export constexpr inline auto replace_invalid_utf = pak::replace_invalid_utf_t{};

}
