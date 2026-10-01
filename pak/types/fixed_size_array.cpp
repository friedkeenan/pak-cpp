export module pak:types.fixed_size_array;

import std;

import :io.reader;
import :io.writer;
import :types.core;

namespace pak::types {

    export template<pak::data_type Element, std::size_t Size>
    struct fixed_size_array : pak::data_type_interface<fixed_size_array<Element, Size>> {
        using value_type = std::array<typename Element::value_type, Size>;

        [[no_unique_address]] Element _element;

        consteval explicit fixed_size_array(const Element &element)
        :
            _element(element)
        {}

        constexpr auto element(this const fixed_size_array &self) -> const Element & {
            return self._element;
        }

        constexpr auto static_size_impl(this const fixed_size_array &self) -> std::size_t
            requires (
                pak::static_sized_data_type<Element>

                or Size <= 0
            )
        {
            if constexpr (Size <= 0) {
                return 0;
            } else {
                return self._element.static_size() * Size;
            }
        }

        template<pak::reader R>
        constexpr auto unpack_impl(this const fixed_size_array &self, R &reader) -> auto {
            using Result = [:
                Element::rebind_unpack_result(^^R)
                    .with_value(^^value_type)
                    .build()
            :];

            if constexpr (Size <= 0) {
                /* Zero-sized C arrays are disallowed, so they need special handling. */

                return Result();
            } else {
                union UninitArray {
                    Element::value_type elements[Size];

                    constexpr UninitArray() {}

                    constexpr ~UninitArray() {
                        for (auto &elem : this->elements) {
                            std::destroy_at(std::addressof(elem));
                        }
                    }
                };

                UninitArray array;

                for (auto &elem : array.elements) {
                    auto elem_result = self._element.unpack(reader);

                    if (elem_result.has_error()) {
                        return Result(pak::subsume_error, std::move(elem_result));
                    }

                    std::construct_at(std::addressof(elem), *std::move(elem_result));
                }

                /*
                    NOTE: We move each element twice,
                    once out of the individual result
                    when unpacking, and again here
                    when transforming into a 'std::array'.

                    We could eliminate this latter move
                    by not using the intermediate C array,
                    but then we would have to utilize
                    some sort of recursive mechanism
                    in order to keep the elements as
                    being uninitialized to start.

                    I prefer this solution over that.

                    TODO: In the event of a "try" operator,
                    such as is proposed in P2561, then
                    this could likely be solved better
                    with that, and this should be removed.
                */
                return Result(std::to_array(
                    std::move(array.elements)
                ));
            }
        }

        template<pak::writer W>
        constexpr auto pack_impl(this const fixed_size_array &self, W &writer, const value_type &value) -> auto {
            using Result = [: Element::pack_result(^^W) :];

            for (const auto &elem : value) {
                auto elem_result = self._element.pack(writer, elem);

                if (elem_result.has_error()) {
                    return elem_result;
                }
            }

            return Result();
        }
    };
}
