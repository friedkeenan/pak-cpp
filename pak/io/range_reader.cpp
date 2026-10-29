export module pak:io.range_reader;

import std;

import :byte;
import :errors;
import :expected;
import :io.reader;

import :impl.concepts;

namespace pak {

    namespace impl {

        /*
            This is a sentinel adaptor which
            is used with a 'std::counted_iterator',
            and which compares equal to it if
            the counted iterator's length has
            been expended, or if its base iterator
            has reached the wrapped sentinel.

            It changes the counted iterator's length
            to be an upper bound rather than the
            exact value of the range's length.
        */
        template<std::semiregular Sentinel>
        struct at_most_sentinel {
            [[no_unique_address]] Sentinel _sentinel;

            template<typename Iter>
            requires (std::sentinel_for<Sentinel, Iter>)
            friend constexpr auto operator ==(const std::counted_iterator<Iter> &lhs, const at_most_sentinel &rhs) -> bool {
                return (
                    /* The counted iterator has expended its length. */
                    lhs == std::default_sentinel

                    /* Or its base iterator has reached our sentinel. */
                    or lhs.base() == rhs._sentinel
                );
            }

            template<typename Iter>
            requires (std::sized_sentinel_for<Sentinel, Iter>)
            friend constexpr auto operator -(const at_most_sentinel &lhs, const std::counted_iterator<Iter> &rhs) -> std::iter_difference_t<Iter> {
                return std::min(
                    std::default_sentinel - rhs,

                    lhs._sentinel - rhs.base()
                );
            }

            template<typename Iter>
            requires (std::sized_sentinel_for<Sentinel, Iter>)
            friend constexpr auto operator -(const std::counted_iterator<Iter> &lhs, const at_most_sentinel &rhs) -> std::iter_difference_t<Iter> {
                return -(rhs - lhs);
            }
        };

        /*
            This is an extended version of
            'std::saturating_cast' which
            works for integer-like types,
            which we need in order to work
            with any iterator's difference type.
        */
        template<typename T>
        constexpr auto saturated_size(const std::size_t size) -> T {
            if constexpr (std::integral<T>) {
                /*
                    Character types are integer-like types,
                    but cannot be passed to 'std::saturating_cast'.
                */
                using Underlying = [: impl::underlying_integer_of(^^T) :];

                return static_cast<T>(
                    std::saturating_cast<Underlying>(size)
                );
            } else {
                /*
                    NOTE: According to the C++26 standard,
                    any integer-class type must be wider
                    than all integral types, and since
                    'std::size_t' is required to be an
                    integral type, then any 'std::size_t'
                    value would fit in an integer-class
                    type, even if it were signed.

                    However, this will no longer be true
                    when '_BitInt' types get standardized,
                    as they will be integral types, but
                    will be able to be wider than the
                    integer-class types which already exist.

                    And so we future-proof this here by
                    checking the maximum, even though
                    in standard C++26, we wouldn't have to.
                */
                if (size < std::numeric_limits<T>::max()) {
                    return std::numeric_limits<T>::max();
                }

                return static_cast<T>(size);
            }
        }

    }

    export template<pak::byte_iterator Iter, std::sentinel_for<Iter> Sentinel = Iter>
    struct range_reader : pak::reader_interface<range_reader<Iter, Sentinel>> {
        using _range_t = std::ranges::subrange<Iter, Sentinel>;

        [[no_unique_address]] _range_t _range;

        template<typename R>
        requires (std::constructible_from<_range_t, R>)
        constexpr explicit range_reader(R &&rng)
        :
            _range(std::forward<R>(rng))
        {}

        constexpr auto remaining_bytes_impl(this const range_reader &self) -> std::size_t
            requires (
                std::ranges::sized_range<const _range_t &>

                and impl::convertible_to_without_narrowing<
                    std::ranges::range_size_t<const _range_t &>,

                    std::size_t
                >
            )
        {
            return std::ranges::size(self._range);
        }

        constexpr auto is_at_end_impl(this const range_reader &self) -> bool {
            return self._range.empty();
        }

        constexpr auto read_exactly_impl(this range_reader &self, const std::span<pak::byte> output) -> pak::expected<void, error::partial_read> {
            using difference_type = std::iter_difference_t<Iter>;

            const auto output_size = impl::saturated_size<difference_type>(output.size());

            auto copy_result = std::ranges::copy(
                std::counted_iterator(self._range.begin(), output_size),

                impl::at_most_sentinel{self._range.end()},

                output.begin()
            );

            /* Advance our internal range to the new iterator. */
            self._range = _range_t(
                std::move(copy_result.in).base(),
                self._range.end()
            );

            if (copy_result.out != output.end()) {
                /*
                    We couldn't read the amount requested,
                    so return an error which indicates
                    how much we did manage to read.
                */
                return std::unexpected(error::partial_read{
                    .num_bytes_read = static_cast<std::size_t>(
                        /*
                            NOTE: The yielded 'out' iterator
                            will always be '>= output.begin()'.
                        */
                        copy_result.out - output.begin()
                    )
                });
            }

            return {};
        }
    };

    template<typename R>
    range_reader(R &&) -> range_reader<
        std::ranges::iterator_t<R>,
        std::ranges::sentinel_t<R>
    >;

}
