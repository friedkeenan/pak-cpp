export module pak:io.at_most_reader;

import std;

import :errors;
import :io.reader;

namespace pak {

    export template<pak::reader R>
    struct at_most_reader : pak::reader_interface<at_most_reader<R>> {
        R *_underlying;
        std::size_t _max_remaining;

        constexpr at_most_reader(R &underlying, std::size_t max_size)
        :
            _underlying(std::addressof(underlying)),
            _max_remaining(max_size)
        {}

        /*
            NOTE: We do not provide a non-const
            accessor for the underlying reader,
            since that could allow the user to
            read from that reader without updating
            the max remaining bytes of this reader.
        */
        constexpr auto underlying(this const at_most_reader &self) -> const R & {
            return *self._underlying;
        }

        constexpr auto is_at_end_impl(this const at_most_reader &self) -> bool {
            return self._max_remaining <= 0 or self._underlying->is_at_end();
        }

        constexpr auto remaining_bytes_impl(this const at_most_reader &self) -> std::size_t
            requires (pak::sized_reader<R> or not pak::bounded_reader<R>)
        {
            if constexpr (pak::sized_reader<R>) {
                return std::min(self._max_remaining, self._underlying->remaining_bytes());
            } else {
                return self._max_remaining;
            }
        }

        constexpr auto read_exactly_impl(this at_most_reader &self, const std::span<pak::byte> output) -> auto {
            using Result = [:
                pak::rebind_reader_result(^^R)
                    .with_added_errors({
                        ^^error::partial_read
                    })
                    .build()
            :];

            const auto real_output = std::span(
                output.data(),
                std::min(output.size(), self._max_remaining)
            );

            auto read_result = self._underlying->read_exactly(real_output);
            if (read_result.has_error()) {
                /*
                    If there is a 'partial_read' error,
                    then update our max remaining bytes.
                */
                read_result.error_unchecked().maybe_visit([&](const auto &error) {
                    if constexpr (std::same_as<decltype(error), const error::partial_read &>) {
                        self._max_remaining -= error.num_bytes_read;
                    }
                });

                return Result(pak::subsume_error, std::move(read_result));
            }

            self._max_remaining -= real_output.size();

            if (real_output.size() < output.size()) {
                return Result(std::unexpected(
                    error::partial_read{
                        .num_bytes_read = real_output.size()
                    }
                ));
            }

            return Result();
        }
    };

}
