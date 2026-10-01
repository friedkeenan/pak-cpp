export module pak:types.prefixed_optional;

import :const_error;
import :io.reader;
import :io.writer;
import :types.core;

namespace pak {

    namespace types {

        export template<pak::data_type Underlying, pak::data_type Prefix>
        requires (std::same_as<typename Prefix::value_type, bool>)
        struct prefixed_optional : pak::data_type_interface<prefixed_optional<Underlying, Prefix>> {
            using value_type = std::optional<typename Underlying::value_type>;

            [[no_unique_address]] Underlying _underlying;
            [[no_unique_address]] Prefix     _prefix;

            consteval prefixed_optional(const Underlying &underlying, const Prefix &prefix)
            :
                _underlying(underlying),
                _prefix(prefix)
            {}

            constexpr auto underlying(this const prefixed_optional &self) -> const Underlying & {
                return self._underlying;
            }

            constexpr auto prefix(this const prefixed_optional &self) -> const Prefix & {
                return self._prefix;
            }

            template<pak::reader R>
            constexpr auto unpack_impl(this const prefixed_optional &self, R &reader) -> auto {
                using Result = [:
                    Prefix::rebind_unpack_result(^^R)
                        .with_added_errors_from(Underlying::unpack_result(^^R))
                        .with_value(^^value_type)
                        .build()
                :];

                auto prefix_result = self._prefix.unpack(reader);
                if (prefix_result.has_error()) {
                    return Result(pak::subsume_error, std::move(prefix_result));
                }

                if (not *prefix_result) {
                    return Result();
                }

                return Result(self._underlying.unpack(reader));
            }

            template<pak::writer W>
            constexpr auto pack_impl(this const prefixed_optional &self, W &writer, const value_type &value) -> auto {
                using Result = [:
                    Prefix::rebind_pack_result(^^W)
                        .with_added_errors_from(Underlying::pack_result(^^W))
                        .build()
                :];

                if (value.has_value()) {
                    auto prefix_result = self._prefix.pack(writer, true);
                    if (prefix_result.has_error()) {
                        return Result(pak::subsume_error, std::move(prefix_result));
                    }

                    return Result(self._underlying.pack(writer, *value));
                }

                return Result(self._prefix.pack(writer, false));
            }
        };

    }

    export consteval auto optional(const pak::proto_type underlying, const pak::proto_type prefix) -> pak::proto_type {
        if (prefix.value_type() != ^^bool) {
            pak::const_error(
                "Provided optional prefix does not have a boolean value type",

                {prefix.constant()}
            );
        }

        return pak::proto_type::construct(^^types::prefixed_optional, {
            underlying.constant(),
            prefix.constant()
        });
    }

}
