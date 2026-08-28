module pak:impl.concepts;

import std;

namespace pak::impl {

    template<typename T, typename U>
    concept unqualified_same_as = std::same_as<std::remove_cvref_t<T>, std::remove_cvref_t<U>>;

    /*
        We use this to get around not being able to
        spell 'T[1]' directly in a 'requires' expression.
    */
    template<typename T>
    using single_elem_array = T[1];

    template<typename From, typename To>
    concept convertible_to_without_narrowing = requires {
        impl::single_elem_array<To>{std::declval<From>()};
    };

    template<typename LHS, typename RHS = LHS>
    concept compares_equal = requires(const LHS &lhs, const RHS &rhs) {
        { lhs == rhs } -> std::convertible_to<bool>;
    };

    template<typename LHS, typename RHS = LHS>
    concept compares_not_equal = requires(const LHS &lhs, const RHS &rhs) {
        { lhs != rhs } -> std::convertible_to<bool>;
    };

    template<typename LHS, typename RHS = LHS>
    concept compares_less = requires(const LHS &lhs, const RHS &rhs) {
        { lhs < rhs } -> std::convertible_to<bool>;
    };

    template<typename LHS, typename RHS = LHS>
    concept compares_greater = requires(const LHS &lhs, const RHS &rhs) {
        { lhs > rhs } -> std::convertible_to<bool>;
    };

    template<typename LHS, typename RHS = LHS>
    concept compares_less_equal = requires(const LHS &lhs, const RHS &rhs) {
        { lhs <= rhs } -> std::convertible_to<bool>;
    };

    template<typename LHS, typename RHS = LHS>
    concept compares_greater_equal = requires(const LHS &lhs, const RHS &rhs) {
        { lhs >= rhs } -> std::convertible_to<bool>;
    };

}
