export module pak:types.basic_enum;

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

            template<typename Source, typename Destination>
            constexpr inline bool source_can_exceed = []() {
                if constexpr (std::same_as<Destination, bool>) {
                    if constexpr (std::same_as<Source, bool>) {
                        /* A bool cannot exceed a bool. */

                        return false;
                    } else {
                        /* Only an integer type with a bit width of 1 can never exceed a bool. */

                        return pak::impl::bit_width_of(^^Source) != 1;
                    }
                } else if constexpr (std::same_as<Source, bool>) {
                    /* A boolean can fit in any other integral type. */

                    return false;
                } else {
                    return (
                        pak::impl::cmp_less(
                            std::numeric_limits<Source>::min(),
                            std::numeric_limits<Destination>::min()
                        )

                        or pak::impl::cmp_greater(
                            std::numeric_limits<Source>::max(),
                            std::numeric_limits<Destination>::max()
                        )
                    );
                }

            }();

        }

        export template<pak::data_type Underlying, typename Enum>
        requires (
            is_integral_type(^^typename Underlying::value_type)

            and is_enum_type(^^Enum)
        )
        struct basic_enum : pak::data_type_interface<basic_enum<Underlying, Enum>> {
            using value_type = Enum;

            [[no_unique_address]] Underlying _underlying;

            consteval explicit basic_enum(const Underlying &underlying)
            :
                _underlying(underlying)
            {}

            constexpr auto underlying(this const basic_enum &self) -> const Underlying & {
                return self._underlying;
            }

            constexpr auto static_size_impl(this const basic_enum &self) -> std::size_t
                requires (pak::static_sized_data_type<Underlying>)
            {
                return self._underlying.static_size();
            }

            template<pak::reader R>
            constexpr auto unpack_impl(this const basic_enum &self, R &reader) -> auto {
                using EnumUnderlying = [: underlying_type(^^Enum) :];

                static constexpr bool UnderlyingCanExceedEnum = impl::source_can_exceed<
                    typename Underlying::value_type,
                    EnumUnderlying
                >;

                using Result = [:
                    Underlying::rebind_unpack_result(^^R)
                        .with_added_errors_if(UnderlyingCanExceedEnum, {
                            ^^error::underlying_value_exceeded_enum
                        })
                        .with_value(^^value_type)
                        .build()
                :];

                auto underlying_result = self._underlying.unpack(reader);
                if (underlying_result.has_error()) {
                    return Result(pak::subsume_error, std::move(underlying_result));
                }

                const auto underlying = *underlying_result;

                if constexpr (UnderlyingCanExceedEnum) {
                    if constexpr (std::same_as<EnumUnderlying, bool>) {
                        if (underlying != 0 and underlying != 1) {
                            return Result(std::unexpected(
                                error::underlying_value_exceeded_enum{}
                            ));
                        }
                    } else {
                        if (
                            pak::impl::cmp_less(
                                underlying,
                                std::numeric_limits<EnumUnderlying>::min()
                            )

                            or pak::impl::cmp_greater(
                                underlying,
                                std::numeric_limits<EnumUnderlying>::max()
                            )
                        ) {
                            return Result(std::unexpected(
                                error::underlying_value_exceeded_enum{}
                            ));
                        }
                    }
                }

                return Result(static_cast<Enum>(
                    underlying
                ));
            }

            template<pak::writer W>
            constexpr auto pack_impl(this const basic_enum &self, W &writer, const value_type value) -> auto {
                using EnumUnderlying = [: underlying_type(^^Enum) :];

                static constexpr bool EnumCanExceedUnderlying = impl::source_can_exceed<
                    EnumUnderlying,
                    typename Underlying::value_type
                >;

                using Result = [:
                    Underlying::rebind_pack_result(^^W)
                        .with_added_errors_if(EnumCanExceedUnderlying, {
                            ^^error::enum_exceeded_underlying_value
                        })
                        .build()
                :];

                const auto underlying = std::to_underlying(value);

                if constexpr (EnumCanExceedUnderlying) {
                    if constexpr (std::same_as<typename Underlying::value_type, bool>) {
                        if (underlying != 0 and underlying != 1) {
                            return Result(std::unexpected(
                                error::enum_exceeded_underlying_value{}
                            ));
                        }
                    } else {
                        if (
                            pak::impl::cmp_less(
                                underlying,
                                std::numeric_limits<typename Underlying::value_type>::min()
                            )

                            or pak::impl::cmp_greater(
                                underlying,
                                std::numeric_limits<typename Underlying::value_type>::max()
                            )
                        ) {
                            return Result(std::unexpected(
                                error::enum_exceeded_underlying_value{}
                            ));
                        }
                    }
                }

                return Result(self._underlying.pack(
                    writer,

                    static_cast<typename Underlying::value_type>(
                        underlying
                    )
                ));
            }
        };

    }

    /*
        This is called 'basic_enum' because there
        are other reasonable ways to serialize an
        enumeration, such as only accepting a
        value if it has been explicitly enumerated,
        or accepting non-enumerated values but
        yielding them as separate from the enumeration.

        This data type takes neither of those options,
        and instead always provides an enumeration
        as long as the unpacked data type can fit
        within the enumeration's underlying type.
    */
    export consteval auto basic_enum(const pak::proto_type underlying, const std::meta::info enum_type) -> pak::proto_type {
        if (not is_integral_type(underlying.value_type())) {
            pak::const_error(
                "Provided data type does not have an integral value type",

                {underlying.constant()}
            );
        }

        if (not is_enum_type(enum_type)) {
            pak::const_error(
                "Provided type is not an enumeration type",

                {enum_type}
            );
        }

        const auto type = substitute(^^types::basic_enum, {
            underlying.type_of(),
            enum_type
        });

        return pak::proto_type::construct(type, {underlying.constant()});
    }

}
