module pak:impl.meta;

import std;

namespace pak::impl {

    template<std::meta::reflection_range R = std::initializer_list<std::meta::info>>
    consteval auto satisfies(std::meta::info predicate, R &&args) -> bool {
        return extract<bool>(
            substitute(predicate, std::forward<R>(args))
        );
    }

}
