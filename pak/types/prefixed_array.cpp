export module pak:types.prefixed_array;

import :errors;
import :io.reader;
import :io.writer;
import :types.array_common;
import :types.core;

import :impl.meta;
import :impl.compare;

namespace pak::types {

    export template<
        pak::data_type Element,
        pak::data_type Prefix,
        typename Container
    >
    requires (
        pak::impl::is_integer_type(^^typename Prefix::value_type)

        and impl::sized_sequence_container_of<Container, typename Element::value_type>
    )
    struct prefixed_array : pak::data_type_interface<prefixed_array<Element, Prefix, Container>> {
        using value_type = Container;

        [[no_unique_address]] Element _element;
        [[no_unique_address]] Prefix  _prefix;

        consteval prefixed_array(const Element &element, const Prefix &prefix)
        :
            _element(element),
            _prefix(prefix)
        {}

        constexpr auto element(this const prefixed_array &self) -> const Element & {
            return self._element;
        }

        constexpr auto prefix(this const prefixed_array &self) -> const Prefix & {
            return self._prefix;
        }

        template<pak::reader R>
        constexpr auto unpack_impl(this const prefixed_array &self, R &reader) -> auto {
            static constexpr bool MaybeNegativeSize = is_signed_type(^^typename Prefix::value_type);

            static constexpr bool HasMaxSize = requires(const Container &c) {
                { c.max_size() } -> std::same_as<std::ranges::range_size_t<decltype(c)>>;
            };

            using Result = [:
                Prefix::rebind_unpack_result(^^R)
                    .with_added_errors_from(Element::unpack_result(^^R))
                    .with_added_errors_if(MaybeNegativeSize, {
                        ^^error::negative_size_requested
                    })
                    .with_added_errors_if(HasMaxSize, {
                        ^^error::array_exceeded_max_size
                    })
                    .with_value(^^value_type)
                    .build()
            :];

            auto size_result = self._prefix.unpack(reader);
            if (size_result.has_error()) {
                return Result(pak::subsume_error, std::move(size_result));
            }

            if constexpr (MaybeNegativeSize) {
                if (*size_result < 0) {
                    return Result(std::unexpected(
                        error::negative_size_requested{}
                    ));
                }
            }

            auto container = Container();

            if constexpr (HasMaxSize) {
                if (pak::impl::cmp_greater(*size_result, std::as_const(container).max_size())) {
                    return Result(std::unexpected(
                        error::array_exceeded_max_size{}
                    ));
                }
            }

            if constexpr (impl::reservable_container<Container>) {
                using ContainerSize = std::ranges::range_size_t<decltype(container)>;

                static constexpr bool PrefixCanExceedSize = pak::impl::cmp_greater(
                    std::numeric_limits<typename Prefix::value_type>::max(),
                    std::numeric_limits<ContainerSize>::max()
                );

                /*
                    If the container has a max size, then the
                    specified size should already be known as suitable.
                */
                if constexpr (PrefixCanExceedSize and not HasMaxSize) {
                    if (pak::impl::cmp_less_equal(*size_result, std::numeric_limits<ContainerSize>::max())) {
                        container.reserve(static_cast<ContainerSize>(*size_result));
                    }
                } else {
                    container.reserve(static_cast<ContainerSize>(*size_result));
                }
            }

            for (auto _ : std::views::indices(*size_result)) {
                auto elem_result = self._element.unpack(reader);
                if (elem_result.has_error()) {
                    return Result(pak::subsume_error, std::move(elem_result));
                }

                impl::container_append(container, *std::move(elem_result));
            }

            return Result(std::move(container));
        }

        template<pak::writer W>
        constexpr auto pack_impl(this const prefixed_array &self, W &writer, const value_type &value) -> auto {
            static constexpr bool SizeCanExceedPrefix = pak::impl::cmp_greater(
                std::numeric_limits<std::ranges::range_size_t<decltype(value)>>::max(),
                std::numeric_limits<typename Prefix::value_type>::max()
            );

            using Result = [:
                Prefix::rebind_pack_result(^^W)
                    .with_added_errors_from(Element::pack_result(^^W))
                    .with_added_errors_if(SizeCanExceedPrefix, {
                        ^^error::array_too_large_for_prefix
                    })
                    .build()
            :];

            /* NOTE: We don't consider whether this could be negative. */
            const auto size = std::ranges::size(value);

            if constexpr (SizeCanExceedPrefix) {
                if (pak::impl::cmp_greater(size, std::numeric_limits<typename Prefix::value_type>::max())) {
                    return Result(std::unexpected(
                        error::array_too_large_for_prefix{}
                    ));
                }
            }

            auto prefix_result = self._prefix.pack(writer, static_cast<typename Prefix::value_type>(
                size
            ));

            if (prefix_result.has_error()) {
                return Result(pak::subsume_error, std::move(prefix_result));
            }

            for (const auto &elem : value) {
                auto elem_result = self._element.pack(writer, elem);
                if (elem_result.has_error()) {
                    return Result(pak::subsume_error, std::move(elem_result));
                }
            }

            return Result();
        }

        consteval auto with_container(this const prefixed_array &self, std::meta::info container) -> pak::proto_type {
            if (is_template(container)) {
                container = impl::deduce_container(container, ^^Container);
            }

            if (not pak::impl::satisfies(^^impl::sized_sequence_container_of, {container, ^^typename Element::value_type})) {
                pak::const_error(
                    "Provided type is not a suitable sequence container of the array element",

                    {container, dealias(^^typename Element::value_type)}
                );
            }

            const auto array_type = substitute(^^types::prefixed_array, {
                ^^Element, ^^Prefix, container
            });

            return pak::proto_type::construct(array_type, {
                std::meta::reflect_constant(self._element),
                std::meta::reflect_constant(self._prefix)
            });
        }
    };

}
