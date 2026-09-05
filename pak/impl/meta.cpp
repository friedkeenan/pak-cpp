module pak:impl.meta;

import std;

import :const_error;

namespace pak::impl {

    template<std::meta::reflection_range R = std::initializer_list<std::meta::info>>
    consteval auto satisfies(std::meta::info predicate, R &&args) -> bool {
        if (not can_substitute(predicate, args)) {
            auto error_args = std::vector{predicate};

            error_args.append_range(std::forward<R>(args));

            pak::const_error(
                "Provided arguments were unsuitable for the predicate",

                error_args
            );
        }

        return extract<bool>(
            substitute(predicate, std::forward<R>(args))
        );
    }

    consteval auto copy_cvref(std::meta::info source, std::meta::info destination) -> std::meta::info {
        destination = remove_cvref(destination);

        if (is_lvalue_reference_type(source)) {
            destination = add_lvalue_reference(destination);
        } else if (is_rvalue_reference_type(source)) {
            destination = add_rvalue_reference(destination);
        }

        if (is_const_type(source)) {
            destination = add_const(destination);
        }

        if (is_volatile_type(source)) {
            destination = add_volatile(destination);
        }

        return destination;
    }

}
