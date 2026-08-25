export module pak:io.writer;

import std;

import :byte;
import :expected;
import :impl.dummy_range;

namespace pak {

    export template<typename T>
    concept byte_range = (
        std::ranges::input_range<T>

        and std::same_as<std::ranges::range_value_t<T>, pak::byte>
    );

    namespace impl {

        using dummy_byte_range = impl::dummy_range<pak::byte>;

    }

    /* Forward declare. */
    export template<typename Derived>
    requires (
        std::is_class_v<Derived>

        and std::same_as<std::remove_cvref_t<Derived>, Derived>
    )
    struct writer_interface;

    export template<typename T>
    concept writer = (
        std::derived_from<
            std::remove_cvref_t<T>,
            pak::writer_interface<std::remove_cvref_t<T>>
        >

        and requires(T &writer) {
            { writer.write_exactly_impl(std::declval<      impl::dummy_byte_range &>()) } -> impl::void_expected;
            { writer.write_exactly_impl(std::declval<const impl::dummy_byte_range &>()) } -> impl::void_expected;
            { writer.write_exactly_impl(std::declval<      impl::dummy_byte_range  >()) } -> impl::void_expected;
            { writer.write_exactly_impl(std::declval<const impl::dummy_byte_range  >()) } -> impl::void_expected;
        }
    );

    export template<typename Derived>
    requires (
        std::is_class_v<Derived>

        and std::same_as<std::remove_cvref_t<Derived>, Derived>
    )
    struct writer_interface {
        constexpr auto write_exactly(this Derived &self, pak::byte_range auto &&bytes) -> auto
            requires (pak::writer<Derived>)
        {
            return self.write_exactly_impl(std::forward<decltype(bytes)>(bytes));
        }
    };

    namespace impl {

        /* For the internal use of other components. */
        struct dummy_writer : pak::writer_interface<dummy_writer> {
            struct error {};

            dummy_writer() = delete;

            auto write_exactly_impl(this dummy_writer, pak::byte_range auto &&) -> pak::expected<void, error>;
        };

    }
}
