export module pak:packet.subpacket;

import std;

import :const_error;
import :errors;
import :io.reader;
import :io.writer;
import :packet.collect;
import :packet.core;
import :types.core;
import :variant;

import :impl.meta;

namespace pak {

    namespace types {

        export template<pak::packet_definition Definition>
        struct subpacket : pak::data_type_interface<subpacket<Definition>> {
            using value_type = pak::packet<Definition>;

            static constexpr auto static_size_impl() -> std::size_t
                requires (value_type::has_static_size())
            {
                return value_type::static_size();
            }

            template<pak::reader R>
            static constexpr auto unpack_impl(R &reader) -> auto {
                return value_type::unpack(reader);
            }

            template<pak::writer W>
            static constexpr auto pack_impl(W &writer, const value_type &value) -> auto {
                return value.pack(writer);
            }
        };

        namespace impl {

            consteval auto first_equality_comparable_annotation(
                const std::meta::info entity,
                const std::meta::info type
            ) -> std::meta::info {
                for (const auto annotation : annotations_of(entity)) {
                    if (pak::impl::satisfies(
                        ^^std::equality_comparable_with,

                        {type_of(annotation), type}
                    )) {
                        return annotation;
                    }
                }

                pak::const_error(
                    "Provided entity has no equality-comparable annotations with the provided type",

                    {entity, type}
                );
            }

        }

        export template<pak::data_type Discriminant, pak::packet_definition... Definitions>
        requires (
            std::equality_comparable<typename Discriminant::value_type>

            and sizeof...(Definitions) > 0

            and (
                pak::impl::has_equality_comparable_annotation(
                    ^^Definitions,
                    ^^typename Discriminant::value_type
                )

                and ...
            )

            and not pak::impl::contains_duplicates({
                ^^Definitions...
            })
        )
        struct subpacket_set : pak::data_type_interface<subpacket_set<Discriminant, Definitions...>> {
            using value_type = pak::variant<pak::packet<Definitions>...>;

            static constexpr auto _collection = [:
                pak::collect_packets({
                    ^^Definitions...
                })
            :];

            [[no_unique_address]] Discriminant _discriminant;

            consteval explicit subpacket_set(const Discriminant &discriminant)
            :
                _discriminant(discriminant)
            {}

            constexpr auto discriminant(this const subpacket_set &self) -> const Discriminant & {
                return self._discriminant;
            }

            constexpr auto static_size_impl(this const subpacket_set &self) -> std::size_t
                requires (
                    pak::static_sized_data_type<Discriminant>

                    and (pak::packet<Definitions>::has_static_size() and ...)

                    and (
                        (
                            pak::packet<Definitions>::static_size()

                            == pak::packet<Definitions...[0]>::static_size()
                        )

                        and ...
                    )
                )
            {
                return self._discriminant.static_size() + pak::packet<Definitions...[0]>::static_size();
            }

            template<pak::reader R>
            constexpr auto unpack_impl(this const subpacket_set &self, R &reader) -> auto {
                using Result = [:
                    Discriminant::rebind_unpack_result(^^R)
                        .with_added_errors({
                            ^^error::no_available_subpacket
                        })
                        .with_added_errors_from({
                            pak::packet<Definitions>::unpack_result(^^R)...
                        })
                        .with_value(^^value_type)
                        .build()
                :];

                auto discriminant_result = self._discriminant.unpack(reader);
                if (discriminant_result.has_error()) {
                    return Result(pak::subsume_error, std::move(discriminant_result));
                }

                return _collection.visit_with_annotation(*discriminant_result, [&](auto subpacket) {
                    return Result(subpacket.unpack(reader));
                }).or_else([]() {
                    return Result(std::unexpected(
                        error::no_available_subpacket{}
                    ));
                });
            }

            template<pak::writer W>
            constexpr auto pack_impl(this const subpacket_set &self, W &writer, const value_type &value) -> auto {
                using Result = [:
                    Discriminant::rebind_pack_result(^^W)
                        .with_added_errors_from({
                            pak::packet<Definitions>::pack_result(^^W)...
                        })
                        .build()
                :];

                return value.visit([&]<typename Packet>(const Packet &subpacket) {
                    static constexpr auto Annotation = impl::first_equality_comparable_annotation(
                        Packet::definition(),
                        ^^typename Discriminant::value_type
                    );

                    auto discriminant_result = self._discriminant.pack(
                        writer, [: constant_of(Annotation) :]
                    );

                    if (discriminant_result.has_error()) {
                        return Result(pak::subsume_error, std::move(discriminant_result));
                    }

                    return Result(subpacket.pack(writer));
                });
            }
        };

    }

    export template<std::meta::reflection_range R = std::initializer_list<std::meta::info>>
    consteval auto subpacket_set(const pak::proto_type discriminant, R &&definitions) -> pak::proto_type {
        if (not impl::satisfies(^^std::equality_comparable, {discriminant.value_type()})) {
            pak::const_error(
                "Provided discriminant data type does not have an equality-comparable value type",

                {discriminant.constant()}
            );
        }

        auto args = std::vector<std::meta::info>();

        for (auto definition : std::forward<R>(definitions)) {
            definition = dealias(definition);

            if (not pak::is_packet_definition(definition)) {
                pak::const_error(
                    "Provided reflection is not of a packet definition",

                    {definition}
                );
            }

            if (not impl::has_equality_comparable_annotation(definition, discriminant.value_type())) {
                pak::const_error(
                    "Provided packet definition has no suitable annotation for the provided discriminant",

                    {definition, discriminant.constant()}
                );
            }

            if (std::ranges::contains(args, definition)) {
                pak::const_error(
                    "Provided packet definition was already provided",

                    {definition}
                );
            }

            args.push_back(definition);
        }

        args.insert(args.begin(), discriminant.type_of());

        const auto type = substitute(^^types::subpacket_set, args);

        return pak::proto_type::construct(type, {
            discriminant.constant()
        });
    }

}
