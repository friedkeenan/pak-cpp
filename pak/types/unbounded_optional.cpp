export module pak:types.unbounded_optional;

import :io.reader;
import :io.writer;
import :types.core;

namespace pak {

    namespace types {

        export template<pak::data_type Underlying>
        struct unbounded_optional : pak::data_type_interface<unbounded_optional<Underlying>> {
            using value_type = std::optional<typename Underlying::value_type>;

            [[no_unique_address]] Underlying _underlying;

            consteval explicit unbounded_optional(const Underlying &underlying)
            :
                _underlying(underlying)
            {}

            constexpr auto underlying(this const unbounded_optional &self) -> const Underlying & {
                return self._underlying;
            }

            template<pak::reader R>
            constexpr auto unpack_impl(this const unbounded_optional &self, R &reader) -> auto {
                using Result = [:
                    Underlying::rebind_unpack_result(^^R)
                        .with_value(^^value_type)
                        .build()
                :];

                if (reader.is_at_end()) {
                    return Result();
                }

                return Result(self._underlying.unpack(reader));
            }

            template<pak::writer W>
            constexpr auto pack_impl(this const unbounded_optional &self, W &writer, const value_type &value) -> auto {
                using Result = [: Underlying::pack_result(^^W) :];

                if (value.has_value()) {
                    return self._underlying.pack(writer, *value);
                }

                return Result();
            }
        };

    }

    export consteval auto optional(const pak::proto_type underlying) -> pak::proto_type {
        return pak::proto_type::construct(^^types::unbounded_optional, {
            underlying.constant()
        });
    }

}
