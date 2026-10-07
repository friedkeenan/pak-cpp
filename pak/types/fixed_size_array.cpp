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

            /*
                TODO: In the event that a 'try'
                operator ever gets standardized,
                such as is proposed by P2561,
                then see about using that here.
            */

            if constexpr (Size <= 0) {
                /* Zero-sized C arrays are disallowed, so they need special handling. */

                return Result();
            } else {
                union UninitArray {
                    [: Element::unpack_result(^^R) :] elem_results[Size];

                    constexpr UninitArray() {}

                    constexpr ~UninitArray() {
                        for (auto &result : this->elem_results) {
                            std::destroy_at(std::addressof(result));
                        }
                    }
                };

                UninitArray array;

                for (auto &result : array.elem_results) {
                    /*
                        NOTE: By performing an in-place
                        'new' of the result, we are able
                        to avoid one move of the element.
                    */
                    new (std::addressof(result)) auto(self._element.unpack(reader));

                    if (result.has_error()) {
                        return Result(pak::subsume_error, std::move(result));
                    }
                }

                static constexpr auto [...Indices] = std::make_index_sequence<Size>{};

                return Result(std::array{
                    *std::move(array.elem_results[Indices])...
                });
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
