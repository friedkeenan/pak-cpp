export module pak:types.integer;

import std;

import :byte;
import :const_error;
import :io.reader;
import :io.writer;
import :types.core;

import :impl.concepts;

namespace pak {

    namespace types {

        namespace impl {

            template<typename UnsignedInteger>
            constexpr inline int bit_width_of_helper = std::bit_width(
                /*
                    The value range of unsigned integer
                    types goes from 0 to 2^(N-1) inclusive,
                    where N is the width of the integer type.

                    The maximum value will therefore
                    need every bit in the type's width
                    to be represented,
                */
                std::numeric_limits<UnsignedInteger>::max()
            );

            consteval auto bit_width_of(std::meta::info type) -> int {
                /*
                    A signed type has the same
                    width as its corresponding
                    unsigned integer type.
                */
                type = pak::impl::make_unsigned(type);

                return extract<int>(substitute(
                    ^^impl::bit_width_of_helper, {type}
                ));
            }

            consteval auto max_value_width(std::meta::info type) -> int {
                return impl::bit_width_of(type) - is_signed_type(type);
            }

            consteval auto is_integer_type(std::meta::info type) {
                /* NOTE: This will include character types. */
                return (
                    is_integral_type(type)

                    and remove_cv(type) != ^^bool
                );
            }

            /*
                Shifting an integer by an
                amount greater than or equal
                to its width is undefined behavior.

                That could end up applying to
                even a shift by 8, since we
                could be working with an integer
                which only has a width of 8 bits.

                Normally however, integer promotion
                would kick in and it would not end
                up as an issue, because the shift
                would be applied to an 'int', which
                has a width of at least 16 bits.

                But that would not be the case with
                a '_BitInt' type, which does not
                perform any integer promotions.

                And so we instead use the following
                functions, which shift the integer
                in two parts in order to avoid the UB.
            */
            template<typename T>
            constexpr auto shift_left_8(T value) -> T {
                value <<= 7;
                value <<= 1;

                return value;
            }


            template<typename T>
            constexpr auto shift_right_8(T value) -> T {
                value >>= 7;
                value >>= 1;

                return value;
            }
        }

        export struct integer_marshal_info {
            std::endian endian;
            int         bit_width;
            bool        is_signed;

            static consteval auto _check_type(std::meta::info type) -> void {
                if (not impl::is_integer_type(type)) {
                    pak::const_error(
                        "Provided type is not a non-bool integer type",

                        {type}
                    );
                }
            }

            consteval auto can_bit_cast_into(this const integer_marshal_info &self, std::meta::info type) -> bool {
                _check_type(type);

                return (
                    bit_size_of(^^pak::byte) == 8

                    and (self.endian == std::endian::native or self.bit_width == 8)

                    and std::cmp_equal(bit_size_of(type), self.bit_width)

                    and impl::bit_width_of(type) == self.bit_width

                    and self.is_signed == is_signed_type(type)
                );
            }

            consteval auto has_supported_endian_for(this const integer_marshal_info &self, std::meta::info type) -> bool {
                _check_type(type);

                return (
                    self.endian == std::endian::little

                    or self.endian == std::endian::big

                    or self.can_bit_cast_into(type)
                );
            }

            consteval auto max_value_width(this const integer_marshal_info &self) -> int {
                return self.bit_width - self.is_signed;
            }

            consteval auto value_range_fits_into(this const integer_marshal_info &self, std::meta::info type) -> bool {
                _check_type(type);

                if (self.is_signed and is_unsigned_type(type)) {
                    return false;
                }

                return self.max_value_width() <= impl::max_value_width(type);
            }

            consteval auto has_exact_value_range_of(this const integer_marshal_info &self, std::meta::info type) -> bool {
                _check_type(type);

                if (self.is_signed != is_signed_type(type)) {
                    return false;
                }

                return self.max_value_width() == impl::max_value_width(type);
            }

            consteval auto can_marshal_into(this const integer_marshal_info &self, std::meta::info type) -> bool {
                return (
                    impl::is_integer_type(type)

                    and self.bit_width % 8 == 0

                    and self.value_range_fits_into(type)

                    and self.has_supported_endian_for(type)
                );
            }

            consteval auto with_endian(this const integer_marshal_info &self, std::endian endian) -> integer_marshal_info {
                return {
                    .endian    = endian,
                    .bit_width = self.bit_width,
                    .is_signed = self.is_signed
                };
            }
        };

        export template<
            typename T,

            types::integer_marshal_info MarshalInfo = {
                .endian    = std::endian::little,
                .bit_width = impl::bit_width_of(^^T),
                .is_signed = is_signed_type(^^T)
            }
        >
        requires (MarshalInfo.can_marshal_into(^^T))
        struct integer : pak::data_type_interface<integer<T, MarshalInfo>> {
            using value_type = T;

            static consteval auto marshal_info() -> types::integer_marshal_info {
                return MarshalInfo;
            }

            static constexpr auto endian() -> std::endian {
                return MarshalInfo.endian;
            }

            static constexpr auto is_within_value_range(const T value) noexcept -> bool {
                if constexpr (MarshalInfo.has_exact_value_range_of(^^T)) {
                    return true;
                } else {
                    static constexpr auto MaxValue = static_cast<T>(
                        std::numeric_limits<T>::max() >> (
                            impl::max_value_width(^^T) - MarshalInfo.max_value_width()
                        )
                    );

                    static constexpr auto MinValue = []() {
                        if constexpr (MarshalInfo.is_signed) {
                            return static_cast<T>(
                                -MaxValue - 1
                            );
                        } else {
                            return T{};
                        }
                    }();

                    return value <= MaxValue and value >= MinValue;
                }
            }

            static constexpr auto static_size_impl() -> std::size_t {
                return MarshalInfo.bit_width / 8;
            }

            template<pak::reader R>
            static constexpr auto unpack_impl(R &reader) -> auto {
                std::array<pak::byte, MarshalInfo.bit_width / 8> data;

                return reader.read_exactly(data).transform([&]() {
                    if constexpr (MarshalInfo.can_bit_cast_into(^^T)) {
                        return std::bit_cast<T>(data);
                    } else {
                        using UnsignedT = std::make_unsigned_t<T>;

                        auto result = UnsignedT{};

                        if constexpr (MarshalInfo.endian == std::endian::little) {
                            for (const auto byte : data | std::views::reverse) {
                                result = impl::shift_left_8(result);

                                result |= pak::to_integer<UnsignedT>(byte);
                            }
                        } else {
                            /* Big endian. */

                            for (const auto byte : data) {
                                result = impl::shift_left_8(result);

                                result |= pak::to_integer<UnsignedT>(byte);
                            }
                        }

                        if constexpr (MarshalInfo.is_signed and impl::bit_width_of(^^T) != MarshalInfo.bit_width) {
                            static constexpr auto SignBoundary = static_cast<UnsignedT>(
                                UnsignedT{1} << (MarshalInfo.bit_width - 1)
                            );

                            if (result >= SignBoundary) {
                                /*
                                    Wrap the value around to the
                                    proper signed representation.
                                */
                                result -= SignBoundary;
                                result -= SignBoundary;
                            }
                        }

                        return std::bit_cast<T>(result);
                    }
                });
            }

            template<pak::writer W>
            static constexpr auto pack_impl(W &writer, const T value) -> auto {
                static constexpr bool ValueCanExceedRange = not MarshalInfo.has_exact_value_range_of(^^T);

                using Result = [:
                    pak::rebind_writer_result(^^W)
                        .with_added_errors_if(ValueCanExceedRange, {
                            ^^error::exceeded_integer_range
                        })
                        .build()
                :];

                if constexpr (ValueCanExceedRange) {
                    if (not is_within_value_range(value)) {
                        return Result(std::unexpected(error::exceeded_integer_range{
                            .bit_width = MarshalInfo.bit_width,
                            .is_signed = MarshalInfo.is_signed
                        }));
                    }
                }

                using UnsignedT = std::make_unsigned_t<T>;

                auto unsigned_value = std::bit_cast<UnsignedT>(value);

                if constexpr (MarshalInfo.is_signed and MarshalInfo.bit_width != impl::bit_width_of(^^UnsignedT)) {
                    static constexpr auto ValueSignBit = static_cast<UnsignedT>(
                        UnsignedT{1} << (impl::bit_width_of(^^UnsignedT) - 1)
                    );

                    static constexpr auto MarshalSignBit = static_cast<UnsignedT>(
                        UnsignedT{1} << (MarshalInfo.bit_width - 1)
                    );

                    if ((unsigned_value & ValueSignBit) != 0) {
                        /* Remove the value's sign bit. */
                        unsigned_value &= ~ValueSignBit;

                        /* Add the proper sign bit for marshaling. */
                        unsigned_value |= MarshalSignBit;
                    }
                }

                std::array<pak::byte, MarshalInfo.bit_width / 8> data;

                if constexpr (MarshalInfo.can_bit_cast_into(^^T)) {
                    data = std::bit_cast<decltype(data)>(unsigned_value);
                } else if constexpr (MarshalInfo.endian == std::endian::little) {
                    for (auto &byte : data) {
                        byte = static_cast<pak::byte>(
                            unsigned_value & 0xFF
                        );

                        unsigned_value = impl::shift_right_8(unsigned_value);
                    }
                } else {
                    /* Big endian. */

                    for (auto &byte : data | std::views::reverse) {
                        byte = static_cast<pak::byte>(
                            unsigned_value & 0xFF
                        );

                        unsigned_value = impl::shift_right_8(unsigned_value);
                    }
                }

                return Result(writer.write_exactly(data));
            }

            static constexpr auto little_endian() -> auto
                requires (
                    MarshalInfo.with_endian(std::endian::little).can_marshal_into(^^T)
                )
            {
                return integer<T, MarshalInfo.with_endian(std::endian::little)>{};
            }

            static constexpr auto big_endian() -> auto
                requires (
                    MarshalInfo.with_endian(std::endian::big).can_marshal_into(^^T)
                )
            {
                return integer<T, MarshalInfo.with_endian(std::endian::big)>{};
            }

            static constexpr auto native_endian() -> auto
                requires (
                    MarshalInfo.with_endian(std::endian::native).can_marshal_into(^^T)
                )
            {
                return integer<T, MarshalInfo.with_endian(std::endian::native)>{};
            }
        };

    }

    /*
        NOTE: We use the '*_least*_t' aliases
        in order to support platforms where
        there may not be an exact-width type.

        TODO: Use '_BitInt' types eventually.
    */
    export constexpr inline auto uint8 = types::integer<std::uint_least8_t, {
        .endian    = std::endian::little,
        .bit_width = 8,
        .is_signed = false
    }>{};

    export constexpr inline auto int8 = types::integer<std::int_least8_t, {
        .endian    = std::endian::little,
        .bit_width = 8,
        .is_signed = true
    }>{};

    export constexpr inline auto uint16 = types::integer<std::uint_least16_t, {
        .endian    = std::endian::little,
        .bit_width = 16,
        .is_signed = false
    }>{};

    export constexpr inline auto int16 = types::integer<std::int_least16_t, {
        .endian    = std::endian::little,
        .bit_width = 16,
        .is_signed = true
    }>{};

    export constexpr inline auto uint32 = types::integer<std::uint_least32_t, {
        .endian    = std::endian::little,
        .bit_width = 32,
        .is_signed = false
    }>{};

    export constexpr inline auto int32 = types::integer<std::int_least32_t, {
        .endian    = std::endian::little,
        .bit_width = 32,
        .is_signed = true
    }>{};

    export constexpr inline auto uint64 = types::integer<std::uint_least64_t, {
        .endian    = std::endian::little,
        .bit_width = 64,
        .is_signed = false
    }>{};

    export constexpr inline auto int64 = types::integer<std::int_least64_t, {
        .endian    = std::endian::little,
        .bit_width = 64,
        .is_signed = true
    }>{};

}
