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

}
