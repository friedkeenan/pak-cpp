export module pak:io.reader;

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
    struct reader_interface;

    export template<typename T>
    concept reader = (
        std::derived_from<
            std::remove_cvref_t<T>,
            pak::reader_interface<std::remove_cvref_t<T>>
        >

        and requires(T &reader, const std::span<pak::byte> output) {
            { reader.read_exactly_impl(output) } -> impl::void_expected;
        }
    );

    export template<pak::reader R>
    using reader_result = decltype(
        std::declval<R &>().read_exactly_impl(std::declval<const std::span<pak::byte> &>())
    );

    export consteval auto rebind_reader_result(std::meta::info reader_type) -> pak::expected_rebinder {
        if (not impl::satisfies(^^pak::reader, {reader_type})) {
            pak::const_error(
                "Provided type does not model 'pak::reader'",

                {reader_type}
            );
        }

        return pak::expected_rebinder(substitute(
            ^^pak::reader_result, {reader_type}
        ));
    }

    export template<typename T>
    concept sized_reader = pak::reader<T> and requires(const T &reader) {
        { reader.remaining_bytes_impl() } -> std::same_as<std::size_t>;
    };

    export template<typename Derived>
    requires (
        std::is_class_v<Derived>

        and std::same_as<std::remove_cvref_t<Derived>, Derived>
    )
    struct reader_interface {
        constexpr auto read_exactly(this Derived &self, const std::span<pak::byte> output) -> auto
            requires (pak::reader<Derived>)
        {
            return self.read_exactly_impl(output);
        }

        constexpr auto remaining_bytes(this const Derived &self) -> std::size_t
            requires (pak::sized_reader<Derived>)
        {
            return self.remaining_bytes_impl();
        }

        /* TODO: Add 'is_at_eof' method? How would that interact with unbounded arrays versus unchecked optionals? */
    };

    namespace impl {

        /* For the internal use of other components. */
        struct dummy_reader : pak::reader_interface<dummy_reader> {
            struct error {};

            dummy_reader() = delete;

            auto read_exactly_impl(this dummy_reader, std::span<pak::byte>) -> pak::expected<void, error>;
        };

    }

}
