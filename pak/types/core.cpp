export module pak:types.core;

import std;

import :expected;
import :io;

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

        and std::is_object_v<impl::data_type_value<T>>

        and std::destructible<impl::data_type_value<T>>

        and requires(const T &type, impl::dummy_reader &reader) {
            { type.unpack_impl(reader) } -> impl::value_expected<impl::data_type_value<T>>;
        }

        and requires(const T &type, impl::dummy_writer &writer, const impl::data_type_value<T> &value) {
            { type.pack_impl(writer, value) } -> impl::void_expected;
        }
    );

    export template<typename T>
    concept static_sized_data_type = pak::data_type<T> and requires(const T &type) {
        { type.static_size_impl() } -> std::same_as<std::size_t>;
    };

    namespace types {

        /* Forward declare. */
        export template<pak::data_type Element, std::size_t Size>
        struct fixed_size_array;

    }

    namespace impl {

        template<pak::static_sized_data_type auto Type>
        constexpr inline auto static_size = Type.static_size();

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

        consteval auto constant(this proto_type self) -> std::meta::info {
            return self._type_object;
        }

        consteval auto type_of(this proto_type self) -> std::meta::info {
            return remove_cv(std::meta::type_of(self.constant()));
        }

        consteval auto has_static_size(this proto_type self) -> bool {
            return impl::satisfies(^^pak::static_sized_data_type, {
                self.type_of()
            });
        }

        consteval auto static_size(this proto_type self) -> std::size_t {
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

        consteval auto value_type(this proto_type self) -> std::meta::info {
            return dealias(substitute(
                ^^impl::data_type_value, {self.type_of()}
            ));
        }

        consteval auto operator [](this proto_type self, const std::size_t size) -> proto_type {
            const auto array_type = substitute(^^types::fixed_size_array, {
                self.type_of(), std::meta::reflect_constant(size)
            });

            return proto_type::construct(array_type, {
                self.constant()
            });
        }
    };

    export template<typename Derived>
    requires (
        std::is_class_v<Derived>

        and std::same_as<std::remove_cvref_t<Derived>, Derived>
    )
    struct data_type_interface {
        consteval data_type_interface() = default;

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

        constexpr auto static_size(this const Derived &self) -> std::size_t
            requires (pak::static_sized_data_type<Derived>)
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
    };

}
