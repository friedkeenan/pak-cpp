export module pak:packet.collect;

import std;

import :const_error;
import :packet.core;

import :impl.meta;

namespace pak {

    export template<typename Definition>
    requires (pak::is_packet_definition(^^Definition))
    struct collected_packet {
        using definition = Definition;
        using value_type = pak::packet<Definition>;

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

        template<pak::reader R>
        static constexpr auto unpack(R &reader) -> auto {
            return value_type::unpack(reader);
        }
    };

    namespace impl {

        consteval auto is_collectible_packet(const std::meta::info entity) {
            return has_identifier(entity) and pak::is_packet_definition(entity);
        }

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
                            return not annotations_of_with_type(definition, ^^Annotation).empty();
                        })
                );

                static_assert(
                    not PacketsWithAnnotation.empty(),

                    "There are no collected packets annotated with the provided annotation type"
                );

                template for (constexpr auto Packet : PacketsWithAnnotation) {
                    static constexpr auto PacketAnnotations = std::define_static_array(
                        annotations_of_with_type(Packet, ^^Annotation)
                    );

                    /*
                        NOTE: This could be turned into
                        a normal 'for' loop if we were
                        to extract out the annotation
                        values instead of storing the
                        annotations reflections.

                        But I don't see much need to,
                        especially since in almost every
                        case there's only going to be
                        one relevant annotation.
                    */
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

    export consteval auto collect_packets(const std::meta::info scope) -> std::meta::info {
        if (not is_namespace(scope)) {
            pak::const_error(
                "Provided scope is not a namespace",

                {scope}
            );
        }

        const auto type = substitute(
            ^^pak::packet_collection,

            members_of(scope, std::meta::access_context::unprivileged())
                | std::views::filter(impl::is_collectible_packet)
                | std::views::transform(std::meta::reflect_constant<std::meta::info>)
        );

        return impl::construct(type, {});
    }

}
