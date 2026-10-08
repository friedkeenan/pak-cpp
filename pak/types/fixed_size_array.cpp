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

        /*
            NOTE: We dispatch to a recursive unpacking
            implementation, in part to lessen the amount
            of moves that we perform during unpacking,
            but mainly because it's just the most
            straightforward and easiest to get right.

            TODO: If a "try" operator ever gets
            standardized, such as is proposed by
            P2561, then we should likely use that.

            In the meantime, if the recursive
            implementation is found to not be
            a suitable one, then an implementation
            based on 'std::inplace_vector' is
            possible, but I do not yet have an
            implementation which supports non-trivial
            types during constant evaluation.
        */
        template<pak::reader R>
        constexpr auto _unpack_impl(this const fixed_size_array &self, R &reader, auto &&... progress) -> auto {
            using Result = [:
                Element::rebind_unpack_result(^^R)
                    .with_value(^^value_type)
                    .build()
            :];

            if constexpr (sizeof...(progress) == Size) {
                return Result(value_type{
                    std::forward<decltype(progress)>(progress)...
                });
            } else {
                auto elem_result = self._element.unpack(reader);
                if (elem_result.has_error()) {
                    return Result(pak::subsume_error, std::move(elem_result));
                }

                return self._unpack_impl(
                    reader,
                    std::forward<decltype(progress)>(progress)...,
                    *std::move(elem_result)
                );
            }
        }

        template<pak::reader R>
        constexpr auto unpack_impl(this const fixed_size_array &self, R &reader) -> auto {
            return self._unpack_impl(reader);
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
