export module pak:types.unsanitized_terminated_string;

import :io.reader;
import :io.writer;
import :types.core;
import :types.string_common;

namespace pak::unsanitized {

    namespace types {

        export template<int CodeUnitWidth, std::endian Endian>
        requires (
            pak::impl::is_valid_code_unit_width(CodeUnitWidth)

            and (Endian == std::endian::little or Endian == std::endian::big)
        )
        struct terminated_string : pak::data_type_interface<terminated_string<CodeUnitWidth, Endian>> {
            using value_type = [: pak::impl::string_for_width(CodeUnitWidth) :];

            static constexpr auto _code_unit = [:
                pak::impl::code_unit_data_type_for(
                    CodeUnitWidth,
                    Endian
                ).constant()
            :];

            value_type::value_type _terminator = {};

            consteval explicit terminated_string(const value_type::value_type terminator)
            :
                _terminator(terminator)
            {}

            consteval terminated_string() = default;

            constexpr auto terminator(this const terminated_string self) -> auto {
                return self._terminator;
            }

            template<pak::reader R>
            constexpr auto unpack_impl(this const terminated_string self, R &reader) -> auto {
                using Result = [:
                    _code_unit.rebind_unpack_result(^^R)
                        .with_added_errors({
                            ^^error::array_exceeded_max_size
                        })
                        .with_value(^^value_type)
                        .build()
                :];

                value_type string;

                for (auto _ : std::views::indices(string.max_size())) {
                    auto unit_result = _code_unit.unpack(reader);
                    if (unit_result.has_error()) {
                        return Result(pak::subsume_error, std::move(unit_result));
                    }

                    if (*unit_result == self._terminator) {
                        return Result(std::move(string));
                    }

                    string.push_back(*unit_result);
                }

                return Result(std::unexpected(
                    error::array_exceeded_max_size{}
                ));
            }

            template<pak::writer W>
            constexpr auto pack_impl(this const terminated_string self, W &writer, const value_type &value) -> auto {
                for (const auto unit : value) {
                    auto unit_result = _code_unit.pack(writer, unit);

                    if (unit_result.has_error()) {
                        return unit_result;
                    }
                }

                return _code_unit.pack(writer, self._terminator);
            }

            static constexpr auto with_terminator(const value_type::value_type terminator) -> terminated_string {
                return terminated_string(terminator);
            }

            constexpr auto little_endian(this const terminated_string self) -> auto {
                return terminated_string<CodeUnitWidth, std::endian::little>(
                    self._terminator
                );
            }

            constexpr auto big_endian(this const terminated_string self) -> auto {
                return terminated_string<CodeUnitWidth, std::endian::big>(
                    self._terminator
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
