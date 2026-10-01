export module pak:types.unbounded_array;

import std;

import :errors;
import :types.array_common;
import :types.core;

import :impl.compare;

namespace pak::types {

    export template<
        pak::data_type Element,
        typename Container
    >
    requires (impl::sequence_container_of<Container, typename Element::value_type>)
    struct unbounded_array : pak::data_type_interface<unbounded_array<Element, Container>> {
        using value_type = Container;

        [[no_unique_address]] Element _element;

        consteval explicit unbounded_array(const Element &element)
        :
            _element(element)
        {}

        constexpr auto element(this const unbounded_array &self) -> const Element & {
            return self._element;
        }

        template<pak::reader R>
        constexpr auto unpack_impl(this const unbounded_array &self, R &reader) -> auto {
            static constexpr bool HasMaxSize = requires(const Container &c) {
                { c.max_size() } -> std::same_as<std::ranges::range_size_t<decltype(c)>>;
            };

            using Result = [:
                Element::rebind_unpack_result(^^R)
                    .with_added_errors_if(HasMaxSize, {
                        ^^error::array_exceeded_max_size
                    })
                    .with_value(^^value_type)
                    .build()
            :];

            auto container = Container();

            if constexpr (
                impl::reservable_container<Container>

                and pak::sized_reader<R>

                and pak::static_sized_data_type<Element>
            ) {
                const auto expected_size = reader.remaining_bytes() / self._element.static_size();

                if constexpr (HasMaxSize) {
                    if (pak::impl::cmp_less_equal(expected_size, std::as_const(container).max_size())) {
                        container.reserve(expected_size);
                    }
                } else {
                    using ContainerSize = std::ranges::range_size_t<Container &>;

                    static constexpr bool MightExceedSizeBounds = pak::impl::cmp_greater(
                        std::numeric_limits<decltype(expected_size)>::max(),
                        std::numeric_limits<ContainerSize>::max()
                    );

                    if constexpr (MightExceedSizeBounds) {
                        if (pak::impl::cmp_less_equal(
                            expected_size,
                            std::numeric_limits<ContainerSize>::max()
                        )) {
                            container.reserve(static_cast<ContainerSize>(expected_size));
                        }
                    } else {
                        container.reserve(static_cast<ContainerSize>(expected_size));
                    }
                }
            }

            if constexpr (HasMaxSize) {
                for (auto _ : std::views::indices(std::as_const(container).max_size())) {
                    if (reader.is_at_end()) {
                        return Result(std::move(container));
                    }

                    auto elem_result = self._element.unpack(reader);
                    if (elem_result.has_error()) {
                        return Result(pak::subsume_error, std::move(elem_result));
                    }

                    impl::container_append(container, *std::move(elem_result));
                }

                /* If the max size was reached, but we unpacked all the elements. */
                if (reader.is_at_end()) {
                    return Result(std::move(container));
                }

                return Result(std::unexpected(
                    error::array_exceeded_max_size{}
                ));
            } else {
                while (true) {
                    if (reader.is_at_end()) {
                        return Result(std::move(container));
                    }

                    auto elem_result = self._element.unpack(reader);
                    if (elem_result.has_error()) {
                        return Result(pak::subsume_error, std::move(elem_result));
                    }

                    impl::container_append(container, *std::move(elem_result));
                }
            }
        }

        template<pak::writer W>
        constexpr auto pack_impl(this const unbounded_array &self, W &writer, const value_type &value) -> auto {
            using Result = [: Element::pack_result(^^W) :];

            for (const auto &elem : value) {
                auto elem_result = self._element.pack(writer, elem);

                if (elem_result.has_error()) {
                    return elem_result;
                }
            }

            return Result();
        }

        consteval auto with_container(this const unbounded_array &self, std::meta::info container) -> pak::proto_type {
            if (is_template(container)) {
                container = impl::deduce_container(container, ^^Container);
            }

            if (not pak::impl::satisfies(^^impl::sequence_container_of, {container, ^^typename Element::value_type})) {
                pak::const_error(
                    "Provided type is not a suitable sequence container of the array element",

                    {container, dealias(^^typename Element::value_type)}
                );
            }

            const auto array_type = substitute(^^types::unbounded_array, {
                ^^Element, container
            });

            return pak::proto_type::construct(array_type, {
                std::meta::reflect_constant(self._element)
            });
        }
    };

}
