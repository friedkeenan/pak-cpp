export module pak:types.paired;

import std;

import :io.reader;
import :io.writer;
import :types.core;

namespace pak {

    namespace types {

        template<pak::data_type First, pak::data_type Second>
        struct paired : pak::data_type_interface<paired<First, Second>> {
            using value_type = std::pair<
                typename First::value_type,
                typename Second::value_type
            >;

            [[no_unique_address]] First  _first;
            [[no_unique_address]] Second _second;

            consteval paired(const First &first, const Second &second)
            :
                _first(first),
                _second(second)
            {}

            constexpr auto first(this const paired &self) -> const First & {
                return self._first;
            }

            constexpr auto second(this const paired &self) -> const Second & {
                return self._second;
            }

            constexpr auto static_size_impl(this const paired &self) -> std::size_t
                requires (
                    pak::static_sized_data_type<First>

                    and pak::static_sized_data_type<Second>
                )
            {
                return self._first.static_size() + self._second.static_size();
            }

            template<pak::reader R>
            constexpr auto unpack_impl(this const paired &self, R &reader) -> auto {
                using Result = [:
                    First::rebind_unpack_result(^^R)
                        .with_added_errors_from(Second::unpack_result(^^R))
                        .with_value(^^value_type)
                        .build()
                :];

                auto first_result = self._first.unpack(reader);
                if (first_result.has_error()) {
                    return Result(pak::subsume_error, std::move(first_result));
                }

                auto second_result = self._second.unpack(reader);
                if (second_result.has_error()) {
                    return Result(pak::subsume_error, std::move(second_result));
                }

                return Result(std::in_place, *std::move(first_result), *std::move(second_result));
            }

            template<pak::writer W>
            constexpr auto pack_impl(this const paired &self, W &writer, const value_type &value) -> auto {
                using Result = [:
                    First::rebind_pack_result(^^W)
                        .with_added_errors_from(Second::pack_result(^^W))
                        .build()
                :];

                auto first_result = self._first.pack(writer, value.first);
                if (first_result.has_error()) {
                    return Result(pak::subsume_error, std::move(first_result));
                }

                return Result(self._second.pack(writer, value.second));
            }
        };

    }

    export consteval auto paired(const pak::proto_type first, const pak::proto_type second) -> pak::proto_type {
        return pak::proto_type::construct(^^types::paired, {
            first.constant(),
            second.constant()
        });
    }

}
