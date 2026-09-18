export module pak:const_error;

import std;

namespace pak {

    namespace impl {

        /*
            When this function gets called during
            constant evaluation, the compiler will
            error, and point the user to a particular
            instantiation of this function template.

            When the compiler points to that instantiation,
            it will list each template parameter to the user,
            which is very useful for providing error information.
        */
        template<auto &What, std::meta::info... ExtraInfo>
        auto const_error() -> void;

        using const_error_fn = auto (*)() -> void;

        template<std::meta::reflection_range R>
        consteval auto make_const_error_function(std::string_view what, R &&extra_info) -> impl::const_error_fn {
            auto args = std::vector{
                std::meta::reflect_constant_string(what)
            };

            args.append_range(std::forward<R>(extra_info));

            /* Wrap the extra info in another layer of reflection to later be substituted. */
            for (auto &info : std::ranges::subrange(args.begin() + 1, args.end())) {
                info = std::meta::reflect_constant(info);
            }

            return extract<impl::const_error_fn>(
                substitute(^^impl::const_error, args)
            );
        }

    }

    /*
        Calling this will cause the compiler
        to abort the constant evaluation,
        yielding a compiler error with some
        helpful information in the diagnostic.

        NOTE: The error that this function
        causes is suitable for use with
        SFINAE, so calling this during
        template substitution is able to
        trim an overload from its overload set.
    */
    export template<std::meta::reflection_range R = std::initializer_list<std::meta::info>>
    [[noreturn]]
    consteval auto const_error(std::string_view what, R &&extra_info) -> void {
        const auto error_fn = impl::make_const_error_function(what, std::forward<R>(extra_info));

        error_fn();
    }

    export [[noreturn]]
    consteval auto const_error(std::string_view what) -> void {
        pak::const_error(what, {});
    }

}
