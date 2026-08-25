module pak:impl.concepts;

import std;

namespace pak::impl {

    template<typename T, typename U>
    concept unqualified_same_as = std::same_as<std::remove_cvref_t<T>, std::remove_cvref_t<U>>;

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
