module pak:impl.meta;

import std;

import :const_error;

namespace pak::impl {

    template<std::meta::reflection_range R = std::initializer_list<std::meta::info>>
    consteval auto satisfies(const std::meta::info predicate, R &&args) -> bool {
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

    consteval auto copy_cvref(const std::meta::info source, std::meta::info destination) -> std::meta::info {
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

    /*
        The standard 'std::make_unsigned' type trait
        does what one would expect for signed and
        unsigned integer types, thaat being yielding
        the corresponding unsigned integer type.

        However, for character types (and enumeration types),
        there are separate rules which state that the
        type trait will yield "the unsigned integer
        type with smallest rank ([conv.rank]) for
        which sizeof(T) == sizeof(type)".

        That allows room for a compiler to provide
        its own extended integer type which has a
        more narrow width than the original type,
        despite having the same size, since integer
        types are allowed to have padding bits.

        We already go out of our way to support
        zany platforms that could have completely
        unconventional integer types, and so
        it would be a shame for that support to
        be subverted by a call to 'std::make_unsigned'.

        So instead here we provide our own function,
        which for the character types works directly
        on their underlying types. In the case of a
        signed or unsigned integer type however, we
        still dispatch to 'std::make_unsigned'.

        We do not care to handle enumeration types.

        TODO: Remove this in the event that it
        is clarified to me that my understanding
        here is incorrect, or if a future standard
        revision alleviates this potential issue.
    */
    consteval auto make_unsigned(const std::meta::info type) -> std::meta::info {
        if (is_enum_type(type)) {
            pak::const_error(
                "Provided type is not a non-bool integral type",

                {type}
            );
        }

        const auto base = remove_cv(type);

        if (base == ^^char) {
            return impl::copy_cvref(type, ^^unsigned char);
        }

        if (base == ^^char8_t) {
            return impl::copy_cvref(type, ^^unsigned char);
        }

        if (base == ^^char16_t) {
            return impl::copy_cvref(type, ^^typename std::uint_least16_t);
        }

        if (base == ^^char32_t) {
            return impl::copy_cvref(type, ^^typename std::uint_least32_t);
        }

        return std::meta::make_unsigned(type);
    }

    template<typename T, auto... Args>
    requires (std::constructible_from<T, decltype((Args))...>)
    constexpr inline T construct_helper = T(Args...);

    consteval auto template_param_forwarded_type_of(std::meta::info constant) {
        /* Values get forwarded as prvalues, objects get forwarded as lvalues. */

        if (is_value(constant)) {
            return type_of(constant);
        }

        return add_lvalue_reference(type_of(constant));
    }

    template<std::meta::reflection_range R = std::initializer_list<std::meta::info>>
    consteval auto construct(std::meta::info type, R &&args) -> std::meta::info {
        auto real_args = std::vector{type};

        real_args.append_range(std::forward<R>(args));

        const auto is_constructible = is_constructible_type(
            type,

            real_args
                | std::views::drop(1)
                | std::views::transform(impl::template_param_forwarded_type_of)
        );

        if (not is_constructible) {
            pak::const_error(
                "Provided type is not suitable to be constructed from the provided arguments",

                real_args
            );
        }

        return constant_of(substitute(
            ^^impl::construct_helper, real_args
        ));
    }

}
