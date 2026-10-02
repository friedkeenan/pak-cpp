export module pak:types.leb128;

import std;

import :errors;
import :io.reader;
import :io.writer;
import :types.core;

import :impl.compare;
import :impl.meta;

namespace pak {

    namespace types {

        namespace impl {

            consteval auto ceil_div(int dividend, int divisor) -> int {
                return (dividend / divisor) + (dividend % divisor != 0);
            }

        }

        export template<typename T, int MaxBits>
        requires (
            pak::impl::is_integer_type(^^T)

            and MaxBits > 0

            and pak::impl::max_value_width(^^T) >= MaxBits
        )
        struct uleb128 : pak::data_type_interface<uleb128<T, MaxBits>> {
            using value_type = T;

            static constexpr auto is_within_value_range(const T value) noexcept -> bool {
                if constexpr (is_unsigned_type(^^T) and MaxBits >= pak::impl::max_value_width(^^T)) {
                    return true;
                } else {
                    static constexpr auto MaxValue = static_cast<T>(
                        std::numeric_limits<T>::max() >> (
                            pak::impl::max_value_width(^^T) - MaxBits
                        )
                    );

                    return value <= MaxValue and value >= 0;
                }
            }

            template<pak::reader R>
            static constexpr auto unpack_impl(R &reader) -> auto {
                using Result = [:
                    pak::rebind_reader_result(^^R)
                        .with_added_errors({
                            ^^error::exceeded_integer_range
                        })
                        .with_value(^^value_type)
                        .build()
                :];

                static constexpr auto MaxBytes = impl::ceil_div(MaxBits, 7);

                auto value = T{};

                for (const auto i : std::views::indices(MaxBytes)) {
                    static constexpr auto ContinueMask  = pak::byte{0b10000000};
                    static constexpr auto ValueBitsMask = pak::byte{0b01111111};

                    pak::byte byte;

                    auto read_result = reader.read_exactly(std::span(&byte, 1));
                    if (read_result.has_error()) {
                        return Result(pak::subsume_error, std::move(read_result));
                    }

                    const auto value_bits = byte & ValueBitsMask;

                    if constexpr (MaxBits % 7 != 0) {
                        if (i >= MaxBytes - 1) {
                            static constexpr int NeededLeadingZeros = (
                                pak::impl::bit_width_of(underlying_type(^^pak::byte))

                                - (MaxBits % 7)
                            );

                            /*
                                Any extra bits in the value
                                bits that would result in
                                exceeding the specified max
                                bits are treated as an error.
                            */
                            if (std::countl_zero(std::to_underlying(value_bits)) < NeededLeadingZeros) {
                                return Result(std::unexpected(
                                    error::exceeded_integer_range{
                                        .bit_width = MaxBits,
                                        .is_signed = false
                                    }
                                ));
                            }
                        }
                    }

                    value |= static_cast<T>(
                        pak::to_integer<T>(value_bits) << (7 * i)
                    );

                    if ((byte & ContinueMask) != pak::byte{}) {
                        continue;
                    }

                    return Result(value);
                }

                return Result(std::unexpected(
                    error::exceeded_integer_range{
                        .bit_width = MaxBits,
                        .is_signed = false
                    }
                ));
            }

            template<pak::writer W>
            static constexpr auto pack_impl(W &writer, T value) -> auto {
                static constexpr bool ValueCanExceedRange = (
                    is_signed_type(^^T)

                    or MaxBits < pak::impl::max_value_width(^^T)
                );

                using Result = [:
                    pak::rebind_writer_result(^^W)
                        .with_added_errors_if(ValueCanExceedRange, {
                            ^^error::exceeded_integer_range
                        })
                        .build()
                :];

                if constexpr (ValueCanExceedRange) {
                    if (not is_within_value_range(value)) {
                        return Result(std::unexpected(
                            error::exceeded_integer_range{
                                .bit_width = MaxBits,
                                .is_signed = false
                            }
                        ));
                    }
                }

                while (true) {
                    static constexpr auto ContinueMask  = pak::byte{0b10000000};
                    static constexpr auto ValueBitsMask = pak::byte{0b01111111};

                    auto byte = static_cast<pak::byte>(
                        value & pak::to_integer<T>(ValueBitsMask)
                    );

                    /*
                        NOTE: We divide by 128
                        instead of shifting left
                        by 7 because we could be
                        working with e.g. a _BitInt(7),
                        which would run into UB
                        if we were to shift it by 7.
                    */
                    value /= 128;

                    if (value != 0) {
                        byte |= ContinueMask;

                        auto write_result = writer.write_exactly(std::span(&byte, 1));
                        if (write_result.has_error()) {
                            return Result(pak::subsume_error, std::move(write_result));
                        }

                        continue;
                    }

                    auto write_result = writer.write_exactly(std::span(&byte, 1));
                    if (write_result.has_error()) {
                        return Result(pak::subsume_error, std::move(write_result));
                    }

                    return Result();
                }
            }
        };

    }

    export consteval auto uleb128(const std::meta::info value_type, const int max_bits) -> pak::proto_type {
        if (not impl::is_integer_type(value_type)) {
            pak::const_error(
                "Provided type is not a non-bool integer type",

                {value_type}
            );
        }

        if (max_bits > impl::max_value_width(value_type)) {
            pak::const_error(
                "Provided type is too narrow for the provided max bits",

                {value_type, std::meta::reflect_constant(max_bits)}
            );
        }

        if (max_bits <= 0) {
            pak::const_error(
                "Provided max bits is not a positive value",

                {std::meta::reflect_constant(max_bits)}
            );
        }

        const auto uleb128_type = substitute(^^types::uleb128, {
            value_type, std::meta::reflect_constant(max_bits)
        });

        return pak::proto_type::construct(uleb128_type, {});
    }

    export consteval auto uleb128(const std::meta::info value_type) -> pak::proto_type {
        if (not impl::is_integer_type(value_type)) {
            pak::const_error(
                "Provided type is not a non-bool integer type",

                {value_type}
            );
        }

        return pak::uleb128(value_type, impl::max_value_width(value_type));
    }

}
