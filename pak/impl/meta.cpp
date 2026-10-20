module pak:impl.meta;

import std;

import :const_error;

namespace pak::impl {

    template<std::meta::reflection_range R = std::initializer_list<std::meta::info>>
    requires (std::ranges::forward_range<R>)
    consteval auto satisfies(const std::meta::info predicate, R &&args) -> bool {
        auto collected_args = std::vector(std::from_range, std::forward<R>(args));

        if (not can_substitute(predicate, collected_args)) {
            collected_args.insert(collected_args.begin(), predicate);

            pak::const_error(
                "Provided arguments were unsuitable for the predicate",

                collected_args
            );
        }

        return extract<bool>(
            substitute(predicate, collected_args)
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

    consteval auto is_integer_type(std::meta::info type) {
        /* NOTE: This will include character types. */
        return (
            is_integral_type(type)

            and remove_cv(type) != ^^bool
        );
    }

    consteval auto underlying_integer_of(std::meta::info type) {
        type = dealias(type);

        if (not impl::is_integer_type(type)) {
            pak::const_error(
                "Provided type is not a non-bool integer type",

                {type}
            );
        }

        const auto base = remove_cv(type);

        if (base == ^^char) {
            if (is_signed_type(^^char)) {
                return impl::copy_cvref(type, ^^signed char);
            }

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

        return type;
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

        return std::meta::make_unsigned(impl::underlying_integer_of(type));
    }

    template<typename UnsignedInteger>
    constexpr inline int bit_width_of_helper = std::bit_width(
        /*
            The value range of unsigned integer
            types goes from 0 to 2^(N-1) inclusive,
            where N is the width of the integer type.

            The maximum value will therefore
            need every bit in the type's width
            to be represented,
        */
        std::numeric_limits<UnsignedInteger>::max()
    );

    consteval auto bit_width_of(std::meta::info type) -> int {
        /*
            A signed type has the same
            width as its corresponding
            unsigned integer type.
        */
        type = impl::make_unsigned(type);

        return extract<int>(substitute(
            ^^impl::bit_width_of_helper, {type}
        ));
    }

    consteval auto max_value_width(std::meta::info type) -> int {
        return pak::impl::bit_width_of(type) - is_signed_type(type);
    }

    template<std::meta::info T, auto... Args>
    requires (requires {
        typename[: T :](Args...);
    })
    constexpr inline auto construct_helper = typename[: T :](Args...);

    template<std::meta::reflection_range R = std::initializer_list<std::meta::info>>
    consteval auto construct(std::meta::info type, R &&args) -> std::meta::info {
        auto real_args = std::vector{std::meta::reflect_constant(type)};

        real_args.append_range(std::forward<R>(args));

        if (not can_substitute(^^impl::construct_helper, real_args)) {
            /* Unwrap the type so the diagnostics report the correct reflection. */
            real_args.front() = extract<std::meta::info>(real_args.front());

            pak::const_error(
                "Provided type is not suitable to be constructed from the provided arguments",

                real_args
            );
        }

        return constant_of(substitute(
            ^^impl::construct_helper, real_args
        ));
    }

    template<std::meta::info Object, std::meta::info Member>
    requires (requires {
        [: Object :].[: Member :];
    })
    constexpr inline auto access_data_member_helper = [: Object :].[: Member :];

    consteval auto access_data_member(const std::meta::info object, const std::meta::info member) -> std::meta::info {
        const auto args = std::vector{
            std::meta::reflect_constant(object),
            std::meta::reflect_constant(member)
        };

        if (not can_substitute(^^impl::access_data_member_helper, args)) {
            pak::const_error(
                "Unable to access member of object",

                {object, member}
            );
        }

        return constant_of(substitute(
            ^^impl::access_data_member_helper, args
        ));
    }

}
