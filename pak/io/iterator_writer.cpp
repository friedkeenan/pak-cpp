export module pak:io.iterator_writer;

import std;

import :byte;
import :expected;
import :io.writer;

namespace pak {

    export template<std::output_iterator<pak::byte> Iter>
    struct iterator_writer : pak::writer_interface<iterator_writer<Iter>> {
        [[no_unique_address]] Iter _iter;

        constexpr explicit iterator_writer(Iter iter)
        :
            _iter(std::move(iter))
        {}

        /*
            NOTE: There is no way to signal
            a failure to write to or advance
            an iterator without a corresponding
            sentinel, and so we do not specify
            any error cases for the write operation.
        */
        constexpr auto write_exactly_impl(this iterator_writer &self, pak::byte_range auto &&bytes) -> pak::expected<void> {
            self._iter = std::ranges::copy(
                std::forward<decltype(bytes)>(bytes),
                self._iter
            ).out;

            return {};
        }
    };

}
