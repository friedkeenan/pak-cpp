export module pak:types.prefixed_string;

import :io.reader;
import :io.writer;
import :types.core;
import :types.unsanitized_prefixed_string;
import :utf;

namespace pak {

    namespace types {

        export template<
            int CodeUnitWidth,
            std::endian Endian,
            pak::data_type Prefix,

            typename Validator = pak::validate_utf_t
        >
        requires (
            unsanitized::types::impl::is_valid_code_unit_width(CodeUnitWidth)

            and (Endian == std::endian::little or Endian == std::endian::big)

            and pak::impl::is_integer_type(^^typename Prefix::value_type)

            and pak::string_validator_for<Validator, typename[:
                unsanitized::types::impl::code_unit_for(CodeUnitWidth)
            :]>
        )
        struct prefixed_string : pak::data_type_interface<
            prefixed_string<CodeUnitWidth, Endian, Prefix, Validator>
        > {
            using _string_t = unsanitized::types::prefixed_string<
                CodeUnitWidth,
                Endian,
                Prefix
            >;

            using value_type = _string_t::value_type;

            [[no_unique_address]] _string_t _string;
            [[no_unique_address]] Validator _validator;

            consteval explicit prefixed_string(const Prefix &prefix)
                requires (is_default_constructible_type(^^Validator))
            :
                _string(prefix),
                _validator()
            {}

            consteval prefixed_string(const Prefix &prefix, Validator validator)
            :
                _string(prefix),
                _validator(std::move(validator))
            {}

            constexpr auto prefix(this const prefixed_string &self) -> const Prefix & {
                return self._string.prefix();
            }

            constexpr auto validator(this const prefixed_string &self) -> const Validator & {
                return self._validator;
            }

            template<pak::reader R>
            constexpr auto unpack_impl(this const prefixed_string &self, R &reader) -> auto {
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
            constexpr auto pack_impl(this const prefixed_string &self, W &writer, const value_type &value) -> auto {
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

            /*
                NOTE: We don't add this as a method
                onto 'proto_type', in contrast to
                'with_container' for array data types.

                Specifying a different validator than
                the default should be relatively rare,
                and so it should not be overmuch burden
                to have to splice in the string data type
                in order to specify a different validator.
            */
            template<pak::string_validator_for<typename value_type::value_type> NewValidator>
            consteval auto with_validator(this const prefixed_string &self, NewValidator new_validator) -> auto {
                return types::prefixed_string<
                    CodeUnitWidth,
                    Endian,
                    Prefix,
                    NewValidator
                >(self.prefix(), std::move(new_validator));
            }
        };

    }

    namespace impl {

        consteval auto prefixed_string(
            const pak::proto_type prefix,
            const int             bit_width,
            const std::endian     endian
        ) -> pak::proto_type {
            if (not impl::is_integer_type(prefix.value_type())) {
                pak::const_error(
                    "Provided string prefix does not have a non-bool integer value type",

                    {prefix.constant()}
                );
            }

            if (not unsanitized::types::impl::is_valid_code_unit_width(bit_width)) {
                pak::const_error(
                    "Provided code unit width is unsuitable for a string",

                    {std::meta::reflect_constant(bit_width)}
                );
            }

            if (endian != std::endian::little and endian != std::endian::big) {
                pak::const_error(
                    "Provided code unit endianness is neither little nor big",

                    {std::meta::reflect_constant(endian)}
                );
            }

            const auto string_type = substitute(^^types::prefixed_string, {
                std::meta::reflect_constant(bit_width),
                std::meta::reflect_constant(endian),
                prefix.type_of()
            });

            return pak::proto_type::construct(string_type, {
                prefix.constant()
            });
        }

    }

    export consteval auto prefixed_u8string(
        const pak::proto_type prefix,
        const std::endian     endian = std::endian::little
    ) -> pak::proto_type {
        return impl::prefixed_string(prefix, 8, endian);
    }

    export consteval auto prefixed_u16string(
        const pak::proto_type prefix,
        const std::endian     endian = std::endian::little
    ) -> pak::proto_type {
        return impl::prefixed_string(prefix, 16, endian);
    }

    export consteval auto prefixed_u32string(
        const pak::proto_type prefix,
        const std::endian     endian = std::endian::little
    ) -> pak::proto_type {
        return impl::prefixed_string(prefix, 32, endian);
    }

}
