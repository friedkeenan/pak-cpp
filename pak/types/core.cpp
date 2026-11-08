export module pak:types.core;

import std;

import :expected;
import :io.reader;
import :io.writer;

import :impl.meta;

import :types.array_common;

namespace pak {

    namespace impl {

        template<typename Type>
        using data_type_value = std::remove_cvref_t<Type>::value_type;

    }

    /* Forward declare. */
    export template<typename Derived>
    requires (
        std::is_class_v<Derived>

        and std::same_as<std::remove_cvref_t<Derived>, Derived>
    )
    struct data_type_interface;

    export template<typename T>
    concept data_type = (
        std::derived_from<
            std::remove_cvref_t<T>,
            pak::data_type_interface<std::remove_cvref_t<T>>
        >

        and std::copyable<std::remove_cvref_t<T>>

        and std::is_structural_v<std::remove_cvref_t<T>>

        and requires {
            typename std::remove_cvref_t<T>::value_type;
        }

        and not std::is_array_v<impl::data_type_value<T>>

        and std::movable<impl::data_type_value<T>>

        and requires(const T &type, impl::dummy_reader &reader) {
            { type.unpack_impl(reader) } -> impl::movable_value_expected<impl::data_type_value<T>>;
        }

        and requires(const T &type, impl::dummy_writer &writer, const impl::data_type_value<T> &value) {
            { type.pack_impl(writer, value) } -> impl::movable_void_expected;
        }
    );

    namespace types {

        /* Forward declare. */
        export template<pak::data_type Element, std::size_t Size>
        struct fixed_size_array;

        /* Forward declare. */
        export template<
            pak::data_type Element,
            pak::data_type Prefix,
            typename Container = std::vector<typename Element::value_type>
        >
        requires (
            pak::impl::is_integer_type(^^typename Prefix::value_type)

            and impl::sized_sequence_container_of<Container, typename Element::value_type>
        )
        struct prefixed_array;

        /* Forward declare. */
        export template<
            pak::data_type Element,
            typename Container = std::vector<typename Element::value_type>
        >
        requires (impl::sequence_container_of<Container, typename Element::value_type>)
        struct unbounded_array;

    }

    namespace impl {

        template<pak::data_type Type, pak::reader Reader>
        using data_type_unpack_result = decltype(
            std::declval<const Type &>().unpack_impl(
                std::declval<Reader &>()
            )
        );

        template<pak::data_type Type, pak::writer Writer>
        using data_type_pack_result = decltype(
            std::declval<const Type &>().pack_impl(
                std::declval<Writer &>(),
                std::declval<const typename Type::value_type &>()
            )
        );

        template<typename DataType>
        constexpr inline bool has_static_size = DataType::has_static_size();

        template<auto DataType>
        constexpr inline auto static_size = DataType.static_size();

        template<auto Array, std::meta::info Container>
        constexpr inline auto with_container = Array.with_container(Container);

    }

    export struct proto_type {
        std::meta::info _type_object;

        template<std::meta::reflection_range R = std::initializer_list<std::meta::info>>
        static consteval auto construct(std::meta::info type, R &&args) -> proto_type {
            return proto_type(
                impl::construct(type, std::forward<R>(args))
            );
        }

        consteval explicit proto_type(std::meta::info type_object) {
            const bool is_suitable_variable = (
                is_variable(type_object)

                and has_static_storage_duration(type_object)

                and not is_reference_type(std::meta::type_of(type_object))
            );

            if (not is_object(type_object) and not is_suitable_variable) {
                pak::const_error(
                    "Provided reflection is not suitable as an object",

                    {type_object}
                );
            }

            type_object = constant_of(type_object);

            if (not impl::satisfies(^^pak::data_type, {std::meta::type_of(type_object)})) {
                pak::const_error(
                    "Provided object does not model 'pak::data_type'",

                    {type_object}
                );
            }

            this->_type_object = type_object;
        }

        template<pak::data_type Type>
        consteval explicit(false) proto_type(const Type &type)
        :
            _type_object(std::meta::reflect_constant(type))
        {}

        consteval auto constant(this const proto_type self) -> std::meta::info {
            return self._type_object;
        }

        consteval auto type_of(this const proto_type self) -> std::meta::info {
            return remove_cv(std::meta::type_of(self.constant()));
        }

        consteval auto has_static_size(this const proto_type self) -> bool {
            return impl::satisfies(^^impl::has_static_size, {
                self.type_of()
            });
        }

        consteval auto static_size(this const proto_type self) -> std::size_t {
            if (not self.has_static_size()) {
                pak::const_error(
                    "The data type does not have a static size",

                    {self.constant()}
                );
            }

            return extract<std::size_t>(substitute(
                ^^impl::static_size, {self.constant()}
            ));
        }

        consteval auto value_type(this const proto_type self) -> std::meta::info {
            return dealias(substitute(
                ^^impl::data_type_value, {self.type_of()}
            ));
        }

        consteval auto unpack_result(this const proto_type self, const std::meta::info reader_type) -> std::meta::info {
            if (not impl::satisfies(^^pak::reader, {reader_type})) {
                pak::const_error(
                    "Provided type does not model 'pak::reader'",

                    {reader_type}
                );
            }

            return dealias(substitute(^^impl::data_type_unpack_result, {
                self.type_of(),
                reader_type
            }));
        }

        consteval auto rebind_unpack_result(this const proto_type self, const std::meta::info reader_type) -> pak::expected_rebinder {
            return pak::expected_rebinder(self.unpack_result(reader_type));
        }

        consteval auto pack_result(this const proto_type self, const std::meta::info writer_type) -> std::meta::info {
            if (not impl::satisfies(^^pak::writer, {writer_type})) {
                pak::const_error(
                    "Provided type does not model 'pak::writer'",

                    {writer_type}
                );
            }

            return dealias(substitute(^^impl::data_type_pack_result, {
                self.type_of(),
                writer_type
            }));
        }

        consteval auto rebind_pack_result(this const proto_type self, const std::meta::info writer_type) -> pak::expected_rebinder {
            return pak::expected_rebinder(self.pack_result(writer_type));
        }

        consteval auto is(this const proto_type self, std::meta::info sort) {
            sort = dealias(sort);

            const auto type = self.type_of();

            if (is_type(sort)) {
                return sort == type;
            }

            if (is_template(sort)) {
                if (not has_template_arguments(type)) {
                    return false;
                }

                return sort == template_of(type);
            }

            pak::const_error(
                "Unable to test whether the data type is of the provided sort",

                {sort}
            );
        }

        /* The index operator overload for fixed size arrays. */
        consteval auto operator [](this const proto_type self, const std::size_t size) -> proto_type {
            const auto array_type = substitute(^^types::fixed_size_array, {
                self.type_of(), std::meta::reflect_constant(size)
            });

            return proto_type::construct(array_type, {
                self.constant()
            });
        }

        /* The index operator overload for prefixed arrays. */
        consteval auto operator [](this const proto_type self, const proto_type prefix) -> proto_type {
            if (not impl::is_integer_type(prefix.value_type())) {
                pak::const_error(
                    "Provided array prefix does not have a non-bool integer value type",

                    {prefix.constant()}
                );
            }

            return proto_type::construct(^^types::prefixed_array, {
                self.constant(),
                prefix.constant()
            });
        }

        /* The index operator overload for unbounded arrays. */
        consteval auto operator [](this const proto_type self) -> proto_type {
            return proto_type::construct(^^types::unbounded_array, {
                self.constant()
            });
        }

        consteval auto with_container(this const proto_type self, const std::meta::info container) -> proto_type {
            if (not self.is(^^types::prefixed_array) and not self.is(^^types::unbounded_array)) {
                pak::const_error(
                    "Unable to specify the container for the data type",

                    {self.constant()}
                );
            }

            return extract<proto_type>(substitute(
                ^^impl::with_container, {
                    self.constant(),
                    std::meta::reflect_constant(container)
                }
            ));
        }

        consteval auto operator ==(const proto_type &) const -> bool = default;
    };

    export template<typename Derived>
    requires (
        std::is_class_v<Derived>

        and std::same_as<std::remove_cvref_t<Derived>, Derived>
    )
    struct data_type_interface {
        consteval data_type_interface() = default;

        static consteval auto unpack_result(const std::meta::info reader_type) -> std::meta::info
            requires (pak::data_type<Derived>)
        {
            if (not impl::satisfies(^^pak::reader, {reader_type})) {
                pak::const_error(
                    "Provided type does not model 'pak::reader'",

                    {reader_type}
                );
            }

            return dealias(substitute(^^impl::data_type_unpack_result, {
                ^^Derived, reader_type
            }));
        }

        static consteval auto rebind_unpack_result(const std::meta::info reader_type) -> pak::expected_rebinder
            requires (pak::data_type<Derived>)
        {
            return pak::expected_rebinder(unpack_result(reader_type));
        }

        static consteval auto pack_result(const std::meta::info writer_type) -> std::meta::info
            requires (pak::data_type<Derived>)
        {
            if (not impl::satisfies(^^pak::writer, {writer_type})) {
                pak::const_error(
                    "Provided type does not model 'pak::writer'",

                    {writer_type}
                );
            }

            return dealias(substitute(^^impl::data_type_pack_result, {
                ^^Derived, writer_type
            }));
        }

        static consteval auto rebind_pack_result(const std::meta::info writer_type) -> pak::expected_rebinder
            requires (pak::data_type<Derived>)
        {
            return pak::expected_rebinder(pack_result(writer_type));
        }

        constexpr auto unpack(this const Derived &self, pak::reader auto &reader) -> auto
            requires (pak::data_type<Derived>)
        {
            return self.unpack_impl(reader);
        }

        /*
            We introduce a dependent 'Self' type to
            delay accessing the 'value_type' of 'Derived',
            and we make it impossible to specify
            by putting it behind an undeduced pack.
        */
        template<typename..., typename Self = Derived>
        constexpr auto pack(this const Derived &self, pak::writer auto &writer, const Self::value_type &value) -> auto
            requires (pak::data_type<Derived>)
        {
            return self.pack_impl(writer, value);
        }

        static consteval auto has_static_size() -> bool
            requires (pak::data_type<Derived>)
        {
            return requires(const Derived &derived) {
                { derived.static_size_impl() } -> std::same_as<std::size_t>;
            };
        }

        constexpr auto static_size(this const Derived &self) -> std::size_t
            requires (pak::data_type<Derived> and has_static_size())
        {
            return self.static_size_impl();
        }

        /* The index operator overload for fixed size arrays. */
        consteval auto operator [](this const Derived &self, const std::size_t size) -> pak::proto_type
            requires (pak::data_type<Derived>)
        {
            const auto array_type = substitute(^^types::fixed_size_array, {
                ^^Derived, std::meta::reflect_constant(size)
            });

            return pak::proto_type::construct(array_type, {
                std::meta::reflect_constant(self)
            });
        }

        /* The index operator overload for prefixed arrays. */
        consteval auto operator [](this const Derived &self, const pak::proto_type prefix) -> pak::proto_type
            requires (pak::data_type<Derived>)
        {
            if (not impl::is_integer_type(prefix.value_type())) {
                pak::const_error(
                    "Provided array prefix does not have a non-bool integer value type",

                    {prefix.constant()}
                );
            }

            return pak::proto_type::construct(^^types::prefixed_array, {
                std::meta::reflect_constant(self),
                prefix.constant()
            });
        }

        /* The index operator overload for unbounded arrays. */
        consteval auto operator [](this const Derived &self) -> auto
            requires (pak::data_type<Derived>)
        {
            return types::unbounded_array(self);
        }

        /* Data types are compared via template-argument-equivalence. */
        friend consteval auto operator ==(const Derived &lhs, const Derived &rhs) -> bool {
            return std::meta::reflect_constant(lhs) == std::meta::reflect_constant(rhs);
        }

        friend consteval auto operator ==(const Derived &, const pak::data_type auto &) -> bool {
            /* Data types of different types can never be equal. */

            return false;
        }

        friend consteval auto operator ==(const Derived &lhs, const pak::proto_type rhs) -> bool {
            return std::meta::reflect_constant(lhs) == rhs.constant();
        }
    };

}
