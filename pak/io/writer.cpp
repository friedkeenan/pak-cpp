export module pak:io.writer;

import std;

import :byte;
import :expected;

namespace pak {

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

        and requires(T &writer, const std::span<const pak::byte> input) {
            { writer.write_exactly_impl(input) } -> impl::movable_void_expected;
        }
    );

    export template<pak::writer W>
    using writer_result = decltype(
        std::declval<W &>().write_exactly_impl(std::declval<const std::span<const pak::byte> &>())
    );

    export consteval auto rebind_writer_result(std::meta::info writer_type) -> pak::expected_rebinder {
        if (not impl::satisfies(^^pak::writer, {writer_type})) {
            pak::const_error(
                "Provided type does not model 'pak::writer'",

                {writer_type}
            );
        }

        return pak::expected_rebinder(substitute(
            ^^pak::writer_result, {writer_type}
        ));
    }

    export template<typename Derived>
    requires (
        std::is_class_v<Derived>

        and std::same_as<std::remove_cvref_t<Derived>, Derived>
    )
    struct writer_interface {
        constexpr auto write_exactly(this Derived &self, const std::span<const pak::byte> input) -> auto
            requires (pak::writer<Derived>)
        {
            return self.write_exactly_impl(input);
        }
    };

    namespace impl {

        /* For the internal use of other components. */
        struct dummy_writer : pak::writer_interface<dummy_writer> {
            struct error {};

            dummy_writer() = delete;

            auto write_exactly_impl(this dummy_writer, std::span<const pak::byte>) -> pak::expected<void, error>;
        };

    }
}
