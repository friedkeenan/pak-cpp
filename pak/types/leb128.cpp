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

                    or pak::impl::max_value_width(^^T) > MaxBits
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

                    auto byte = static_cast<pak::byte>(value) & ValueBitsMask;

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

                    return Result(
                        writer.write_exactly(std::span(&byte, 1))
                    );
                }
            }
        };

    }

    export consteval auto uleb128(const std::meta::info value_type, const int max_bits) -> pak::proto_type {
        if (not impl::is_integer_type(value_type)) {
            pak::const_error(
                "Provided value type is not a non-bool integer type",

                {value_type}
            );
        }

        if (max_bits > impl::max_value_width(value_type)) {
            pak::const_error(
                "Provided value type is too narrow for the provided max bits",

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

    namespace types {

        export template<typename T, int MaxBits>
        requires (
            pak::impl::is_integer_type(^^T)

            and is_signed_type(^^T)

            and MaxBits > 0

            and pak::impl::bit_width_of(^^T) >= MaxBits
        )
        struct leb128 : pak::data_type_interface<leb128<T, MaxBits>> {
            using value_type = T;

            static constexpr auto is_within_value_range(const T value) noexcept -> bool {
                if constexpr (MaxBits >= pak::impl::bit_width_of(^^T)) {
                    return true;
                } else {
                    static constexpr auto MaxValue = static_cast<T>(
                        std::numeric_limits<T>::max() >> (
                            pak::impl::bit_width_of(^^T) - MaxBits
                        )
                    );

                    static constexpr auto MinValue = static_cast<T>(
                        -MaxValue - 1
                    );

                    return value <= MaxValue and value >= MinValue;
                }
            }

            template<pak::reader R>
            static constexpr auto unpack_impl(R &reader) -> auto {
                using Result = [:
                    pak::rebind_reader_result(^^R)
                        .with_added_errors({
                            ^^error::exceeded_integer_range
                        })
                        .with_value(^^T)
                        .build()
                :];

                static constexpr auto MaxBytes = impl::ceil_div(MaxBits, 7);

                using UnsignedT = [: pak::impl::make_unsigned(^^T) :];

                auto value = UnsignedT{};

                for (const auto i : std::views::indices(MaxBytes)) {
                    static constexpr auto ContinueMask  = pak::byte{0b10000000};
                    static constexpr auto ValueBitsMask = pak::byte{0b01111111};

                    static constexpr auto SignBitMask = pak::byte{0b01000000};

                    pak::byte byte;

                    auto read_result = reader.read_exactly(std::span(&byte, 1));
                    if (read_result.has_error()) {
                        return Result(pak::subsume_error, std::move(read_result));
                    }

                    const auto value_bits = byte & ValueBitsMask;

                    if constexpr (MaxBits % 7 != 0) {
                        if (i >= MaxBytes - 1) {
                            if ((value_bits & SignBitMask) != pak::byte{}) {
                                static constexpr auto NeededLeadingOnes = (
                                    8 - (MaxBits % 7)
                                );

                                static constexpr auto ShiftToCountOnes = (
                                    /*
                                        If a byte is more than 8 bits,
                                        then 'value_bits' will have some
                                        amount of leading zeros beyond
                                        the 8-bit bounds, which should
                                        not be considered by our code.

                                        And so we shift the value bits
                                        enough so that these leading
                                        zeros will not interfere.
                                    */
                                    pak::impl::bit_width_of(underlying_type(^^pak::byte))

                                    - 8

                                    /*
                                        A shift by at least one is needed
                                        because the continue bit would
                                        interfere with counting the ones.
                                    */
                                    + 1
                                );

                                /*
                                    A negative value must have
                                    the proper sign extension,
                                    otherwise the *true* value
                                    would fall beyond the max bits.
                                */
                                if (std::countl_one(std::to_underlying(value_bits << ShiftToCountOnes)) < NeededLeadingOnes) {
                                    return Result(std::unexpected(
                                        error::exceeded_integer_range{
                                            .bit_width = MaxBits,
                                            .is_signed = true
                                        }
                                    ));
                                }
                            } else {
                                static constexpr auto NeededLeadingZeros = (
                                    pak::impl::bit_width_of(underlying_type(^^pak::byte))

                                    - (MaxBits % 7)

                                    + 1
                                );

                                /*
                                    A non-negative value must
                                    not have any set leading
                                    bits that would cause the
                                    *true* value to fall beyond
                                    the specified max bits.
                                */
                                if (std::countl_zero(std::to_underlying(value_bits)) < NeededLeadingZeros) {
                                    return Result(std::unexpected(
                                        error::exceeded_integer_range{
                                            .bit_width = MaxBits,
                                            .is_signed = true
                                        }
                                    ));
                                }
                            }
                        }
                    }

                    value |= static_cast<UnsignedT>(
                        pak::to_integer<UnsignedT>(value_bits) << (7 * i)
                    );

                    if ((byte & ContinueMask) != pak::byte{}) {
                        continue;
                    }

                    const auto shift_for_negation = 7 * (i + 1);

                    if (shift_for_negation < pak::impl::bit_width_of(^^T)) {
                        if ((value_bits & SignBitMask) != pak::byte{}) {
                            value |= static_cast<UnsignedT>(
                                std::numeric_limits<UnsignedT>::max() << shift_for_negation
                            );
                        }
                    }

                    return Result(std::bit_cast<T>(value));
                }

                return Result(std::unexpected(
                    error::exceeded_integer_range{
                        .bit_width = MaxBits,
                        .is_signed = true
                    }
                ));
            }

            template<pak::writer W>
            static constexpr auto pack_impl(W &writer, value_type value) -> auto {
                static constexpr bool ValueCanExceedRange = (
                    pak::impl::bit_width_of(^^T) > MaxBits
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
                                .is_signed = true
                            }
                        ));
                    }
                }

                while (true) {
                    static constexpr auto ContinueMask  = pak::byte{0b10000000};
                    static constexpr auto ValueBitsMask = pak::byte{0b01111111};

                    auto byte = static_cast<pak::byte>(value) & ValueBitsMask;

                    /*
                        We need to continue writing if
                        either the value has not been
                        expended yet, or if we still
                        need to write the sign bit.

                        That is only the case if
                        the value lies outside the
                        7-bit signed integer range:
                        from -2^6 to 2^6 - 1.
                    */
                    if (value > 63 or value < -64) {
                        byte |= ContinueMask;

                        /*
                            For integer types with a
                            width of 7 or less, we are
                            unable to shift them by
                            7 without invoking UB.

                            However, such types will
                            never enter this condition,
                            since they can only store
                            values within 7 bits, and
                            so will never need any
                            continuation bytes.
                        */

                        /* NOTE: This will perform sign extension. */
                        value >>= 7;

                        auto write_result = writer.write_exactly(std::span(&byte, 1));
                        if (write_result.has_error()) {
                            return Result(pak::subsume_error, std::move(write_result));
                        }

                        continue;
                    }

                    return Result(
                        writer.write_exactly(std::span(&byte, 1))
                    );
                }
            }
        };

    }

    export consteval auto leb128(const std::meta::info value_type, const int max_bits) -> pak::proto_type {
        if (not impl::is_integer_type(value_type)) {
            pak::const_error(
                "Provided value type is not a non-bool integer type",

                {value_type}
            );
        }

        if (not is_signed_type(value_type)) {
            pak::const_error(
                "Provided value type is not a signed type",

                {value_type}
            );
        }

        if (max_bits > impl::bit_width_of(value_type)) {
            pak::const_error(
                "Provided value type is too narrow for the provided max bits",

                {value_type, std::meta::reflect_constant(max_bits)}
            );
        }

        if (max_bits <= 0) {
            pak::const_error(
                "Provided max bits is not a positive value",

                {std::meta::reflect_constant(max_bits)}
            );
        }

        const auto leb128_type = substitute(^^types::leb128, {
            value_type, std::meta::reflect_constant(max_bits)
        });

        return pak::proto_type::construct(leb128_type, {});
    }

    export consteval auto leb128(const std::meta::info value_type) -> pak::proto_type {
        if (not impl::is_integer_type(value_type)) {
            pak::const_error(
                "Provided value type is not a non-bool integer type",

                {value_type}
            );
        }

        return pak::leb128(value_type, impl::bit_width_of(value_type));
    }

}
