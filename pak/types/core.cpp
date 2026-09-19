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
    };

}
