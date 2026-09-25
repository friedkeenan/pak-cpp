module pak:impl.compare;

import std;

import :impl.meta;

/*
    These utilities exist so that we are
    able to compare character types and
    not just signed or unsigned integer types.
*/

namespace pak::impl {

    template<typename T>
    requires (impl::is_integer_type(^^T))
    constexpr auto to_underlying(const T value) -> auto {
        using Underlying = [: impl::underlying_integer_of(^^T) :];

        return static_cast<Underlying>(value);
    }

    template<typename LHS, typename RHS>
    requires (impl::is_integer_type(^^LHS) and impl::is_integer_type(^^RHS))
    constexpr auto cmp_equal(const LHS lhs, const RHS rhs) noexcept -> bool {
        return std::cmp_equal(impl::to_underlying(lhs), impl::to_underlying(rhs));
    }

    template<typename LHS, typename RHS>
    requires (impl::is_integer_type(^^LHS) and impl::is_integer_type(^^RHS))
    constexpr auto cmp_not_equal(const LHS lhs, const RHS rhs) noexcept -> bool {
        return std::cmp_not_equal(impl::to_underlying(lhs), impl::to_underlying(rhs));
    }

    template<typename LHS, typename RHS>
    requires (impl::is_integer_type(^^LHS) and impl::is_integer_type(^^RHS))
    constexpr auto cmp_less(const LHS lhs, const RHS rhs) noexcept -> bool {
        return std::cmp_less(impl::to_underlying(lhs), impl::to_underlying(rhs));
    }

    template<typename LHS, typename RHS>
    requires (impl::is_integer_type(^^LHS) and impl::is_integer_type(^^RHS))
    constexpr auto cmp_greater(const LHS lhs, const RHS rhs) noexcept -> bool {
        return std::cmp_greater(impl::to_underlying(lhs), impl::to_underlying(rhs));
    }

    template<typename LHS, typename RHS>
    requires (impl::is_integer_type(^^LHS) and impl::is_integer_type(^^RHS))
    constexpr auto cmp_less_equal(const LHS lhs, const RHS rhs) noexcept -> bool {
        return std::cmp_less_equal(impl::to_underlying(lhs), impl::to_underlying(rhs));
    }

    template<typename LHS, typename RHS>
    requires (impl::is_integer_type(^^LHS) and impl::is_integer_type(^^RHS))
    constexpr auto cmp_greater_equal(const LHS lhs, const RHS rhs) noexcept -> bool {
        return std::cmp_greater_equal(impl::to_underlying(lhs), impl::to_underlying(rhs));
    }

}
