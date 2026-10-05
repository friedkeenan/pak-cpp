export module pak:types.boolean;

import std;

import :byte;
import :io.reader;
import :io.writer;
import :types.core;

namespace pak {

    namespace types {

        export struct boolean : pak::data_type_interface<boolean> {
            using value_type = bool;

            static constexpr auto static_size_impl() -> std::size_t {
                return 1;
            }

            template<pak::reader R>
            static constexpr auto unpack_impl(R &reader) -> auto {
                pak::byte byte;

                return reader.read_exactly(std::span(&byte, 1)).transform([&]() {
                    return byte != pak::byte{};
                });
            }

            template<pak::writer W>
            static constexpr auto pack_impl(W &writer, const bool value) -> auto {
                const auto byte = static_cast<pak::byte>(value);

                return writer.write_exactly(std::span(&byte, 1));
            }
        };

    }

    export constexpr inline auto boolean = types::boolean{};

    namespace types {

        export template<pak::data_type Underlying>
        requires (std::same_as<typename Underlying::value_type, bool>)
        struct negated : pak::data_type_interface<negated<Underlying>> {
            using value_type = bool;

            [[no_unique_address]] Underlying _underlying;

            consteval explicit negated(const Underlying &underlying)
            :
                _underlying(underlying)
            {}

            constexpr auto underlying(this const negated &self) -> const Underlying & {
                return self._underlying;
            }

            constexpr auto static_size_impl(this const negated &self) -> std::size_t
                requires (pak::static_sized_data_type<Underlying>)
            {
                return self._underlying.static_size();
            }

            template<pak::reader R>
            constexpr auto unpack_impl(this const negated &self, R &reader) -> auto {
                return self._underlying.unpack(reader)
                    .transform([](const bool value) {
                        return not value;
                    });
            }

            template<pak::writer W>
            constexpr auto pack_impl(this const negated &self, W &writer, const bool value) -> auto {
                return self._underlying.pack(writer, not value);
            }
        };

    }

    export consteval auto negated(const pak::proto_type underlying) -> pak::proto_type {
        if (underlying.value_type() != ^^bool) {
            pak::const_error(
                "Provided data type does not have a boolean value type",

                {underlying.constant()}
            );
        }

        return pak::proto_type::construct(^^types::negated, {
            underlying.constant()
        });
    }

}
