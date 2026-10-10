export module pak:packet.collect;

import std;

import :const_error;
import :expected;
import :packet.core;

import :impl.meta;

namespace pak {

    /* Forward declare. */
    export template<pak::packet_definition Definition>
    struct collected_packet;

    namespace impl {

        consteval auto is_collectible_packet(const std::meta::info entity) {
            return has_identifier(entity) and pak::is_packet_definition(entity);
        }

    }

    /* Forward declare. */
    export template<std::meta::info... Definitions>
    requires (impl::is_collectible_packet(Definitions) and ...)
    struct packet_collection;

    namespace impl {

        template<std::meta::reflection_range R = std::initializer_list<std::meta::info>>
        consteval auto packet_collection_type(R &&definitions) -> std::meta::info {
            auto args = std::vector(std::from_range, std::forward<R>(definitions));

            for (auto &definition : args) {
                if (not impl::is_collectible_packet(definition)) {
                    pak::const_error(
                        "Provided reflection is not a collectible packet definition",

                        {definition}
                    );
                }

                definition = std::meta::reflect_constant(definition);
            }

            return substitute(^^pak::packet_collection, args);
        }

        template<typename Definition>
        struct nested_packet_collection {
            /*
                NOTE: We defer to this empty type
                in the case where a definition has
                no empty types, instead of just
                deferring to a 'packet_collection'
                with zero specified packets.

                That's because then every collected
                packet with no nested packets would
                inherit from the same type, preventing
                space optimiations, since objects
                of the same type can never live at
                the same address. And so instead
                we yield this unique empty type.
            */
            struct empty {};

            using type = [:
                []() {
                    const auto definitions = std::vector(std::from_range,
                        members_of(^^Definition, std::meta::access_context::unprivileged())
                            | std::views::filter(impl::is_collectible_packet)
                    );

                    if (definitions.empty()) {
                        return ^^empty;
                    }

                    return impl::packet_collection_type(definitions);
                }()
            :];
        };

    }

    export template<pak::packet_definition Definition>
    struct collected_packet : impl::nested_packet_collection<Definition>::type {
        using value_type = pak::packet<Definition>;

        static consteval auto definition() -> std::meta::info {
            return value_type::definition();
        }

        /* The call operator overload works as an analogue of the constructor. */
        static constexpr auto operator ()(impl::packet_aggregate<Definition> aggregate) -> value_type {
            return value_type(std::move(aggregate));
        }

        static consteval auto has_static_size() -> bool {
            return value_type::has_static_size();
        }

        static consteval auto static_size() -> std::size_t
            requires (has_static_size())
        {
            return value_type::static_size();
        }

        static consteval auto unpack_result(const std::meta::info reader_type) -> std::meta::info {
            return value_type::unpack_result(reader_type);
        }

        static consteval auto rebind_unpack_result(const std::meta::info reader_type) -> pak::expected_rebinder {
            return value_type::rebind_unpack_result(reader_type);
        }

        template<pak::reader R>
        static constexpr auto unpack(R &reader) -> auto {
            return value_type::unpack(reader);
        }

        static consteval auto pack_result(const std::meta::info writer_type) -> std::meta::info {
            return value_type::pack_result(writer_type);
        }

        static consteval auto rebind_pack_result(const std::meta::info writer_type) -> pak::expected_rebinder {
            return value_type::rebind_pack_result(writer_type);
        }

        template<typename F>
        static constexpr auto overload(F &&callable) -> auto {
            return value_type::overload(std::forward<F>(callable));
        }
    };

    namespace impl {

        template<std::meta::info... Definitions>
        requires (impl::is_collectible_packet(Definitions) and ...)
        struct packet_collection_aggregate_factory {
            struct result;

            consteval {
                define_aggregate(
                    ^^result,

                    {
                        data_member_spec(substitute(^^pak::collected_packet, {Definitions}), {
                            .name = identifier_of(Definitions),

                            .no_unique_address = true
                        })...
                    }
                );
            }
        };

        template<std::meta::info... Definitions>
        requires (impl::is_collectible_packet(Definitions) and ...)
        using packet_collection_aggregate = impl::packet_collection_aggregate_factory<Definitions...>::result;

        consteval auto has_equality_comparable_annotation(
            const std::meta::info entity,
            const std::meta::info type
        ) -> bool {
            return std::ranges::any_of(annotations_of(entity), [&](auto annotation) {
                return impl::satisfies(^^std::equality_comparable_with, {
                    type_of(annotation),
                    type
                });
            });
        }

        consteval auto equality_comparable_annotations_of(
            const std::meta::info entity,
            const std::meta::info type
        ) -> std::vector<std::meta::info> {
            auto annotations = annotations_of(entity);

            std::erase_if(annotations, [&](auto annotation) {
                return not impl::satisfies(^^std::equality_comparable_with, {
                    type_of(annotation),
                    type
                });
            });

            return annotations;
        }

    }

    /*
        NOTE: We take in a pack of packet definitions
        so that if packets are collected at some point,
        and then afterwards more packets are added to
        the originating namespace, then collecting
        packets again will not fall back to the prior
        instantiation, which would be out of date.

        We as well accept the definitions as reflections,
        since there can be type aliases which upon
        getting passed to a template would dealias
        to be the same type, with a different name
        and which could conflict with another definition
        within the same namespace.
    */
    export template<std::meta::info... Definitions>
    requires (impl::is_collectible_packet(Definitions) and ...)
    struct packet_collection : impl::packet_collection_aggregate<Definitions...> {
        template<typename Annotation, typename Visitor>
        struct [[nodiscard("You must provide an 'or_else' alternative")]] _visitor_shim {
            const Annotation &_annotation;
            Visitor &&_visitor;

            template<std::invocable Alternative>
            constexpr auto or_else(this _visitor_shim &&self, Alternative &&alternative) -> decltype(auto) {
                static constexpr auto PacketsWithAnnotation = std::define_static_array(
                    std::vector{Definitions...}
                        | std::views::filter([](auto definition) {
                            return impl::has_equality_comparable_annotation(definition, ^^Annotation);
                        })
                );

                static_assert(
                    not PacketsWithAnnotation.empty(),

                    "There are no collected packets which can "
                    "be visited with the provided annotation type"
                );

                template for (constexpr auto Packet : PacketsWithAnnotation) {
                    static constexpr auto PacketAnnotations = std::define_static_array(
                        impl::equality_comparable_annotations_of(Packet, ^^Annotation)
                    );

                    template for (constexpr auto PacketAnnotation : PacketAnnotations) {
                        if (self._annotation == [: constant_of(PacketAnnotation) :]) {
                            return std::invoke(
                                std::forward<Visitor>(self._visitor),

                                pak::collected_packet<typename[: Packet :]>{}
                            );
                        }
                    }
                }

                return std::invoke(std::forward<Alternative>(alternative));
            }
        };

        template<std::equality_comparable Annotation, typename Visitor>
        static constexpr auto visit_with_annotation(const Annotation &annotation, Visitor &&visitor) -> auto {
            return _visitor_shim<Annotation, Visitor>{
                annotation,
                std::forward<Visitor>(visitor)
            };
        }
    };

    export template<std::meta::reflection_range R = std::initializer_list<std::meta::info>>
    consteval auto collect_packets(R &&definitions) -> std::meta::info {
        const auto type = impl::packet_collection_type(std::forward<R>(definitions));

        return impl::construct(type, {});
    }

    export consteval auto collect_packets(const std::meta::info scope) -> std::meta::info {
        if (not is_namespace(scope)) {
            pak::const_error(
                "Provided scope is not a namespace",

                {scope}
            );
        }

        return pak::collect_packets(
            members_of(scope, std::meta::access_context::unprivileged())
                | std::views::filter(impl::is_collectible_packet)
        );
    }

}
