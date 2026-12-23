export module pak:packet.core;

import std;

import :const_error;
import :expected;
import :io.append_writer;
import :io.iterator_writer;
import :io.reader;
import :io.writer;
import :types.core;

import :impl.meta;

namespace pak {

    /* Forward declare. */
    export struct field;

    namespace impl {

        consteval auto is_packet_mixin(const std::meta::info type, const std::meta::info parent) {
            if (not is_type(type)) {
                return false;
            }

            if (not is_complete_type(type)) {
                return false;
            }

            if (not is_class_type(type)) {
                return false;
            }

            if (not is_default_constructible_type(type)) {
                return false;
            }

            if (dealias(type) != type) {
                return false;
            }

            if (not has_parent(type)) {
                return false;
            }

            if (parent_of(type) != parent) {
                return false;
            }

            const auto ctx = std::meta::access_context::unchecked();

            if (not subobjects_of(type, ctx).empty()) {
                return false;
            }

            for (const auto member : members_of(type, ctx)) {
                if (is_special_member_function(member)) {
                    if (is_user_declared(member)) {
                        return false;
                    }

                    continue;
                }

                if (is_constructor(member)) {
                    return false;
                }
            }

            return true;
        }

    }

    /*
        A packet definition must be of the form:

        struct some_packet : some_other_packet... {
            pak::field field_one = some_data_type;
            pak::field field_two = other_data_type;
            ...


            struct mixin {
                ...
            };
        };

        Alternative forms may eventually be allowed.
    */
    export consteval auto is_packet_definition(const std::meta::info type) -> bool {
        if (not is_type(type)) {
            return false;
        }

        if (not is_class_type(type)) {
            return false;
        }

        if (not is_default_constructible_type(type)) {
            return false;
        }

        const auto ctx = std::meta::access_context::unchecked();

        for (const auto base : bases_of(type, ctx)) {
            if (not is_public(base)) {
                return false;
            }

            if (not pak::is_packet_definition(type_of(base))) {
                return false;
            }
        }

        for (const auto member : members_of(type, ctx)) {
            if (not is_public(member)) {
                return false;
            }

            if (has_identifier(member) and identifier_of(member) == "mixin") {
                if (impl::is_packet_mixin(member, type)) {
                    continue;
                }

                return false;
            }

            if (not is_nonstatic_data_member(member)) {
                if (is_function(member) and not is_user_declared(member)) {
                    continue;
                }

                if (pak::is_packet_definition(member)) {
                    continue;
                }

                return false;
            }

            if (type_of(member) != ^^pak::field) {
                return false;
            }
        }

        return true;
    }

    export template<typename T>
    concept packet_definition = pak::is_packet_definition(^^T);

    namespace types {

        /* Forward declare. */
        export template<pak::packet_definition Definition>
        struct subpacket;

    }

    /*
        NOTE: This function needs to be defined
        here so that 'pak::field' can use it.
    */
    export consteval auto subpacket(const std::meta::info definition) -> pak::proto_type {
        if (not pak::is_packet_definition(definition)) {
            pak::const_error(
                "Provided reflection is not of a packet definition",

                {definition}
            );
        }

        const auto subpacket_type = substitute(^^types::subpacket, {definition});

        return pak::proto_type::construct(subpacket_type, {});
    }

    export struct field {
        pak::proto_type _data_type;

        template<std::convertible_to<pak::proto_type> Other>
        consteval explicit(false) field(Other &&other)
        :
            _data_type(std::forward<Other>(other))
        {}

        consteval explicit(false) field(const std::meta::info definition)
        :
            _data_type(pak::subpacket(definition))
        {}

        consteval auto data_type(this const field self) -> pak::proto_type {
            return self._data_type;
        }
    };

    export struct packet_field_info {
        std::string_view name;
        pak::proto_type  data_type;

        constexpr auto operator ==(const packet_field_info &) const -> bool = default;
    };

    export consteval auto fields_of(const std::meta::info definition) -> std::vector<pak::packet_field_info> {
        if (not pak::is_packet_definition(definition)) {
            pak::const_error(
                "Provided reflection is not suitable as a packet definition",

                {definition}
            );
        }

        auto fields = std::vector<pak::packet_field_info>();

        const auto ctx = std::meta::access_context::unchecked();

        for (const auto base : bases_of(definition, ctx)) {
            fields.append_range(pak::fields_of(type_of(base)));
        }

        const auto instance = impl::construct(definition, {});

        for (const auto member : nonstatic_data_members_of(definition, ctx)) {
            const auto field = extract<pak::field>(
                impl::access_data_member(instance, member)
            );

            fields.emplace_back(identifier_of(member), field.data_type());
        }

        return fields;
    }

    /* Forward definition. */
    export template<pak::packet_definition Definition>
    struct packet;

    namespace impl {

        template<pak::packet_definition Definition>
        struct packet_aggregate_factory {
            struct result;

            consteval {
                define_aggregate(
                    ^^result,

                    pak::fields_of(^^Definition)
                        | std::views::transform([](auto info) {
                            return data_member_spec(info.data_type.value_type(), {
                                .name = info.name

                                /*
                                    NOTE: We don't forward on annotations
                                    of a field in a packet definition
                                    onto the data member in the packet value.

                                    This is a conservative decision, since
                                    I'm unsure what usecases there would be
                                    to forward on the annotations, and whether
                                    there could be some sort of conflict
                                    between annotations which make sense for
                                    the packet definition but not the packet value.

                                    In the case that it does become desirable to
                                    forward on annotations, that can be added later.
                                */
                            });
                        })
                );
            }
        };

        template<pak::packet_definition Definition>
        using packet_aggregate = impl::packet_aggregate_factory<Definition>::result;

        consteval auto packet_has_mixin(const std::meta::info definition) -> bool {
            const auto ctx = std::meta::access_context::unchecked();

            for (const auto member : members_of(definition, ctx)) {
                if (not has_identifier(member)) {
                    continue;
                }

                if (identifier_of(member) == "mixin") {
                    return true;
                }
            }

            return std::ranges::any_of(
                bases_of(definition, ctx)
                    | std::views::transform(std::meta::type_of),

                impl::packet_has_mixin
            );
        }

        /*
            This template combines a packet's
            mixins into a properly-shaped
            inheritance tree that the final
            packet value can inherit from.
        */
        template<typename... Definitions>
        struct combine_packet_mixins {
            struct empty {
                struct type {};
            };

            using type = [:
                []() {
                    auto definitions = std::vector{^^Definitions...};

                    std::erase_if(definitions, std::not_fn(impl::packet_has_mixin));

                    if (definitions.empty()) {
                        return ^^empty;
                    }

                    return substitute(^^impl::combine_packet_mixins, definitions);
                }()
            :]::type;
        };

        template<>
        struct combine_packet_mixins<> {
            /*
                NOTE: We do not provide a 'type' member.

                This is because if we were to use
                such a type in the inheritance tree,
                that would result in the same type
                being used in the inheritance tree
                multiple times, which would prevent
                empty-base-optimiziation from working.
            */
        };

        template<typename... Definitions>
        requires (sizeof...(Definitions) > 0 and (impl::packet_has_mixin(^^Definitions) and ...))
        struct combine_packet_mixins<Definitions...> {
            struct type : impl::combine_packet_mixins<Definitions>::type... {};
        };

        template<typename Definition>
        requires (impl::packet_has_mixin(^^Definition) and not requires { typename Definition::mixin; })
        struct combine_packet_mixins<Definition> {
            struct empty {
                struct type {};
            };

            using rest = [:
                []() {
                    auto bases = bases_of(^^Definition, std::meta::access_context::unchecked());

                    if (bases.empty()) {
                        return ^^empty;
                    }

                    std::ranges::transform(bases, bases.begin(), std::meta::type_of);

                    return substitute(^^impl::combine_packet_mixins, bases);
                }()
            :];

            struct type : rest::type {};
        };

        template<typename Definition>
        requires (impl::packet_has_mixin(^^Definition) and requires { typename Definition::mixin; })
        struct combine_packet_mixins<Definition> {
            struct empty {
                struct type {};
            };

            using rest = [:
                []() {
                    auto bases = bases_of(^^Definition, std::meta::access_context::unchecked());

                    if (bases.empty()) {
                        return ^^empty;
                    }

                    std::ranges::transform(bases, bases.begin(), std::meta::type_of);

                    return substitute(^^impl::combine_packet_mixins, bases);
                }()
            :];

            struct type : Definition::mixin, rest::type {};
        };

        template<typename PacketValue, typename F>
        struct packet_overload {
            [[no_unique_address]] F _underlying;

            /*
                NOTE: If I could use deducing this
                for these overloads, then I would.

                Unfortunately, since this class is
                meant for use with 'pak::overloaded',
                which will inherit from this class,
                that makes deducing this unsuitable.
            */

            constexpr auto operator ()(this packet_overload &self, PacketValue &packet) -> decltype(auto)
                requires (
                    std::invocable<F &, PacketValue &>
                )
            {
                return std::invoke(self._underlying, packet);
            }

            constexpr auto operator ()(this packet_overload &self, const PacketValue &packet) -> decltype(auto)
                requires (
                    std::invocable<F &, const PacketValue &>
                )
            {
                return std::invoke(self._underlying, packet);
            }

            constexpr auto operator ()(this packet_overload &self, PacketValue &&packet) -> decltype(auto)
                requires (
                    std::invocable<F &, PacketValue>
                )
            {
                return std::invoke(self._underlying, std::move(packet));
            }

            constexpr auto operator ()(this packet_overload &self, const PacketValue &&packet) -> decltype(auto)
                requires (
                    std::invocable<F &, const PacketValue>
                )
            {
                return std::invoke(self._underlying, std::move(packet));
            }

            constexpr auto operator ()(this const packet_overload &self, PacketValue &packet) -> decltype(auto)
                requires (
                    std::invocable<const F &, PacketValue &>
                )
            {
                return std::invoke(self._underlying, packet);
            }

            constexpr auto operator ()(this const packet_overload &self, const PacketValue &packet) -> decltype(auto)
                requires (
                    std::invocable<const F &, const PacketValue &>
                )
            {
                return std::invoke(self._underlying, packet);
            }

            constexpr auto operator ()(this const packet_overload &self, PacketValue &&packet) -> decltype(auto)
                requires (
                    std::invocable<const F &, PacketValue>
                )
            {
                return std::invoke(self._underlying, std::move(packet));
            }

            constexpr auto operator ()(this const packet_overload &self, const PacketValue &&packet) -> decltype(auto)
                requires (
                    std::invocable<const F &, const PacketValue>
                )
            {
                return std::invoke(self._underlying, std::move(packet));
            }

            constexpr auto operator ()(this packet_overload &&self, PacketValue &packet) -> decltype(auto)
                requires (
                    std::invocable<F, PacketValue &>
                )
            {
                return std::invoke(std::move(self._underlying), packet);
            }

            constexpr auto operator ()(this packet_overload &&self, const PacketValue &packet) -> decltype(auto)
                requires (
                    std::invocable<F, const PacketValue &>
                )
            {
                return std::invoke(std::move(self._underlying), packet);
            }

            constexpr auto operator ()(this packet_overload &&self, PacketValue &&packet) -> decltype(auto)
                requires (
                    std::invocable<F, PacketValue>
                )
            {
                return std::invoke(std::move(self._underlying), std::move(packet));
            }

            constexpr auto operator ()(this packet_overload &&self, const PacketValue &&packet) -> decltype(auto)
                requires (
                    std::invocable<F, const PacketValue>
                )
            {
                return std::invoke(std::move(self._underlying), std::move(packet));
            }

            constexpr auto operator ()(this const packet_overload &&self, PacketValue &packet) -> decltype(auto)
                requires (
                    std::invocable<const F, PacketValue &>
                )
            {
                return std::invoke(std::move(self._underlying), packet);
            }

            constexpr auto operator ()(this const packet_overload &&self, const PacketValue &packet) -> decltype(auto)
                requires (
                    std::invocable<const F, const PacketValue &>
                )
            {
                return std::invoke(std::move(self._underlying), packet);
            }

            constexpr auto operator ()(this const packet_overload &&self, PacketValue &&packet) -> decltype(auto)
                requires (
                    std::invocable<const F, PacketValue>
                )
            {
                return std::invoke(std::move(self._underlying), std::move(packet));
            }

            constexpr auto operator ()(this const packet_overload &&self, const PacketValue &&packet) -> decltype(auto)
                requires (
                    std::invocable<const F, const PacketValue>
                )
            {
                return std::invoke(std::move(self._underlying), std::move(packet));
            }
        };

        /*
            NOTE: We separate out the static
            methods of a packet so that we
            can reduce code duplication for
            'pak::collected_packet', which
            must provide the same interface.
        */
        template<pak::packet_definition Definition>
        struct static_packet_methods {
            static consteval auto definition() -> std::meta::info {
                return ^^Definition;
            }

            static consteval auto data_types() -> std::span<const pak::proto_type> {
                static constexpr auto DataTypes = std::define_static_array(
                    pak::fields_of(^^Definition)
                        | std::views::transform([](auto info) {
                            return info.data_type;
                        })
                );

                return DataTypes;
            }

            static consteval auto nonstatic_members() -> std::span<const std::meta::info> {
                static constexpr auto NonStaticMembers = std::define_static_array(
                    nonstatic_data_members_of(
                        ^^impl::packet_aggregate<Definition>,
                        std::meta::access_context::unchecked()
                    )
                );

                return NonStaticMembers;
            }

            static consteval auto has_static_size() -> bool {
                return std::ranges::all_of(data_types(), [](auto type) {
                    return type.has_static_size();
                });
            }

            static consteval auto static_size() -> std::size_t
                requires (has_static_size())
            {
                std::size_t size = 0;

                for (const auto type : data_types()) {
                    size += type.static_size();
                }

                return size;
            }

            static consteval auto unpack_result(const std::meta::info reader_type) -> std::meta::info {
                if (not impl::satisfies(^^pak::reader, {reader_type})) {
                    pak::const_error(
                        "Provided type does not model 'pak::reader'",

                        {reader_type}
                    );
                }

                return pak::expected_rebinder(^^pak::expected<pak::packet<Definition>>)
                    .with_added_errors_from(
                        data_types()
                            | std::views::transform([&](auto type) {
                                return type.unpack_result(reader_type);
                            })
                    )
                    .build();
            }

            static consteval auto rebind_unpack_result(const std::meta::info reader_type) -> pak::expected_rebinder {
                return pak::expected_rebinder(unpack_result(reader_type));
            }

            /*
                NOTE: We use a recursive unpacking implementation
                because it's the most straightforward one.

                TODO: In the event that a "try" operator
                gets standardized, such as by P2561, then
                we should likely use that instead.

                In the meantime, if the recursive implementation
                is found to be unsuitable, then we could come
                up with an 'uninitialized_tuple' or the like
                which we could then iterate over.
            */
            template<pak::reader R>
            static constexpr auto _unpack(R &reader, auto &&...progress) -> auto {
                using Result = [: unpack_result(^^R) :];

                if constexpr (sizeof...(progress) == data_types().size()) {
                    return Result(pak::packet<Definition>({
                        std::forward<decltype(progress)>(progress)...
                    }));
                } else {
                    auto field_result = [: data_types()[sizeof...(progress)].constant() :].unpack(reader);
                    if (field_result.has_error()) {
                        return Result(pak::subsume_error, std::move(field_result));
                    }

                    return _unpack(
                        reader,
                        std::forward<decltype(progress)>(progress)...,
                        *std::move(field_result)
                    );
                }
            }

            template<pak::reader R>
            static constexpr auto unpack(R &reader) -> auto {
                return _unpack(reader);
            }

            static consteval auto pack_result(const std::meta::info writer_type) -> std::meta::info {
                if (not impl::satisfies(^^pak::writer, {writer_type})) {
                    pak::const_error(
                        "Provided type does not model 'pak::writer'",

                        {writer_type}
                    );
                }

                return pak::expected_rebinder(^^pak::expected<void>)
                    .with_added_errors_from(
                        data_types()
                            | std::views::transform([&](auto type) {
                                return type.pack_result(writer_type);
                            })
                    )
                    .build();
            }

            static consteval auto rebind_pack_result(const std::meta::info writer_type) -> pak::expected_rebinder {
                return pak::expected_rebinder(pack_result(writer_type));
            }

            template<typename F>
            requires (std::constructible_from<std::decay_t<F>, F>)
            static constexpr auto overload(F &&callable) -> auto {
                return impl::packet_overload<pak::packet<Definition>, std::decay_t<F>>{
                    std::forward<F>(callable)
                };
            }
        };

    }

    export template<pak::packet_definition Definition>
    struct packet :
        impl::packet_aggregate<Definition>,
        impl::static_packet_methods<Definition>,
        impl::combine_packet_mixins<Definition>::type
    {
        template<pak::writer W>
        constexpr auto pack(this const packet &self, W &writer) -> auto {
            using Result = [: packet::pack_result(^^W) :];

            template for (constexpr auto [Member, DataType] : std::views::zip(
                packet::nonstatic_members(), packet::data_types()
            )) {
                auto field_result = [: DataType.constant() :].pack(writer, self.[: Member :]);

                if (field_result.has_error()) {
                    return Result(pak::subsume_error, std::move(field_result));
                }
            }

            return Result();
        }

        constexpr auto pack_to_vector(this const packet &self) -> auto {
            auto packed_bytes = std::vector<pak::byte>();

            if constexpr (packet::has_static_size()) {
                packed_bytes.reserve(packet::static_size());
            }

            auto writer = pak::append_writer(packed_bytes);

            return self.pack(writer).transform([&]() {
                return std::move(packed_bytes);
            });
        }

        constexpr auto pack_to_array(this const packet &self) -> auto
            requires (packet::has_static_size())
        {
            std::array<pak::byte, packet::static_size()> packed_bytes;

            auto writer = pak::iterator_writer(packed_bytes.begin());

            return self.pack(writer).transform([&]() {
                return packed_bytes;
            });
        }

        friend constexpr auto operator ==(const packet &lhs, const packet &rhs) -> bool
            requires (
                std::ranges::all_of(packet::nonstatic_members(), [](auto member) {
                    return impl::satisfies(^^std::equality_comparable, {
                        type_of(member)
                    });
                })
            )
        {
            template for (constexpr auto Member : packet::nonstatic_members()) {
                if (lhs.[: Member :] != rhs.[: Member :]) {
                    return false;
                }
            }

            return true;
        }
    };

}
