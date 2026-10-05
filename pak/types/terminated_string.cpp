export module pak:types.terminated_string;

import :io.reader;
import :io.writer;
import :types.core;
import :types.string_common;
import :types.unsanitized_terminated_string;
import :utf;

namespace pak {

    namespace types {

        export template<
            int CodeUnitWidth,
            std::endian Endian,

            typename Validator = pak::validate_utf_t
        >
        requires (
            pak::impl::is_valid_code_unit_width(CodeUnitWidth)

            and (Endian == std::endian::little or Endian == std::endian::big)

            and pak::string_validator_for<Validator, typename[:
                pak::impl::code_unit_for(CodeUnitWidth)
            :]>
        )
        struct terminated_string : pak::data_type_interface<terminated_string<CodeUnitWidth, Endian>> {
            using _string_t = unsanitized::types::terminated_string<
                CodeUnitWidth,
                Endian
            >;

            using value_type = _string_t::value_type;

            [[no_unique_address]] _string_t _string;
            [[no_unique_address]] Validator _validator;

            consteval terminated_string(const value_type::value_type terminator, Validator validator)
            :
                _string(terminator),
                _validator(std::move(validator))
            {}

            consteval explicit terminated_string(const value_type::value_type terminator)
                requires (is_default_constructible_type(^^Validator))
            :
                _string(terminator),
                _validator()
            {}

            consteval terminated_string()
                requires (is_default_constructible_type(^^Validator))
            :
                _string(),
                _validator()
            {}

            constexpr auto terminator(this const terminated_string &self) -> auto {
                return self._string.terminator();
            }

            constexpr auto validator(this const terminated_string &self) -> const Validator & {
                return self._validator;
            }

            template<pak::reader R>
            constexpr auto unpack_impl(this const terminated_string &self, R &reader) -> auto {
                using Result = [:
                    _string_t::rebind_unpack_result(^^R)
                        .with_added_errors_from(invoke_result(
                            ^^const Validator &, {^^const value_type &}
                        ))
                        .build()
                :];

                auto string_result = self._string.unpack(reader);
                if (string_result.has_error()) {
                    return Result(pak::subsume_error, std::move(string_result));
                }

                auto validate_result = std::invoke(
                    self._validator, std::as_const(*string_result)
                );

                if (validate_result.has_error()) {
                    return Result(pak::subsume_error, std::move(validate_result));
                }

                return Result(*std::move(string_result));
            }

            template<pak::writer W>
            constexpr auto pack_impl(this const terminated_string &self, W &writer, const value_type &value) -> auto {
                using Result = [:
                    _string_t::rebind_pack_result(^^W)
                        .with_added_errors_from(invoke_result(
                            ^^const Validator &, {^^const value_type &}
                        ))
                        .build()
                :];

                auto validate_result = std::invoke(
                    self._validator, value
                );

                if (validate_result.has_error()) {
                    return Result(pak::subsume_error, std::move(validate_result));
                }

                return Result(self._string.pack(writer, value));
            }

            constexpr auto with_terminator(this const terminated_string &self, const value_type::value_type terminator) -> auto {
                return terminated_string(terminator, self._validator);
            }

            template<pak::string_validator_for<typename value_type::value_type> NewValidator>
            constexpr auto with_validator(this const terminated_string &self, NewValidator new_validator) -> auto {
                return terminated_string<
                    CodeUnitWidth,
                    Endian,
                    NewValidator
                >(self.terminator(), std::move(new_validator));
            }

            constexpr auto little_endian(this const terminated_string &self) -> auto {
                return terminated_string<CodeUnitWidth, std::endian::little>(
                    self.terminator(),
                    self._validator
                );
            }

            constexpr auto big_endian(this const terminated_string &self) -> auto {
                return terminated_string<CodeUnitWidth, std::endian::big>(
                    self.terminator(),
                    self._validator
                );
            }
        };

    }

    export constexpr inline auto terminated_u8string = types::terminated_string<
        8, std::endian::little
    >{};

    export constexpr inline auto terminated_u16string = types::terminated_string<
        16, std::endian::little
    >{};

    export constexpr inline auto terminated_u32string = types::terminated_string<
        32, std::endian::little
    >{};

}
