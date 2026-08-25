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
