module;

/* Needed for the 'EXIT_FAILURE' macro. */
#include <cstdlib>

#include <fmt/format.h>
#include <fmt/color.h>

export module pak.test;

/* We export these imports for easy use by test files. */
export import std;
export import pak;

namespace pak {

    namespace impl {

        struct test_t {};

    }

    export constexpr inline auto test = impl::test_t{};

    namespace impl {

        using test_fn = auto (*)() -> void;

        consteval auto can_annotate(std::meta::info entity) -> bool {
            return (
                is_type(entity)
                or is_type_alias(entity)
                or is_variable(entity)
                or is_function(entity)
                or is_function_parameter(entity)
                or is_namespace(entity)
                or is_enumerator(entity)
                or is_base(entity)
                or is_nonstatic_data_member(entity)
            );
        }

        consteval auto is_annotated_with(std::meta::info entity, std::meta::info type) -> bool {
            if (not impl::can_annotate(entity)) {
                return false;
            }

            for (const auto annotation : annotations_of(entity)) {
                if (remove_cvref(type_of(constant_of(annotation))) == dealias(type)) {
                    return true;
                }
            }

            return false;
        }

        consteval auto is_test_function(std::meta::info entity) -> bool {
            return is_function(entity) and add_pointer(type_of(entity)) == dealias(^^impl::test_fn);
        }

        consteval auto collect_tests(std::meta::info ns) -> std::vector<impl::test_fn> {
            auto tests = std::vector<impl::test_fn>();

            for (const auto member : members_of(ns, std::meta::access_context::unchecked())) {
                if (not impl::is_annotated_with(member, ^^impl::test_t)) {
                    continue;
                }

                if (not impl::is_test_function(member)) {
                    pak::const_error(
                        std::string("Entity '") + display_string_of(member) + "' was "
                        "annotated with 'pak::test' but is not suitable as a test function",

                        {member}
                    );
                }

                tests.push_back(extract<impl::test_fn>(member));
            }

            return tests;
        }

        consteval auto current_test(std::meta::info scope = std::meta::access_context::current().scope()) -> std::meta::info {
            /* Saved so it can be reported in the case of an error. */
            const auto original_scope = scope;

            while (true) {
                if (impl::is_test_function(scope)) {
                    return scope;
                }

                if (not has_parent(scope) or is_namespace(scope)) {
                    pak::const_error("Unable to find test for current scope", {original_scope});
                }

                scope = parent_of(scope);
            }
        }

        /* Having this information in the template parameters makes the compiler diagnostic better. */
        template<std::meta::info Test, auto &File, std::uint_least32_t Line>
        auto report_error() -> void {
            fmt::println(
                "{}: In test '{}' [at {}:{}]",

                fmt::styled("ERROR",
                    fmt::emphasis::bold |
                    fmt::fg(fmt::color::red)
                ),

                fmt::styled(identifier_of(Test),
                    fmt::fg(fmt::color::red)
                ),

                fmt::styled(File,
                    fmt::fg(fmt::color::golden_rod)
                ),

                fmt::styled(Line,
                    fmt::fg(fmt::color::aqua)
                )
            );
        }

        struct error_reporter {
            using reporter_fn = auto (*)() -> void;

            reporter_fn _report_error;

            consteval error_reporter(std::meta::info test = impl::current_test(), std::source_location loc = std::source_location::current()) {
                const auto file = std::string_view(loc.file_name());

                this->_report_error = extract<reporter_fn>(
                    substitute(^^impl::report_error, {
                        std::meta::reflect_constant(test),
                        std::meta::reflect_constant_string(file),
                        std::meta::reflect_constant(loc.line())
                    })
                );
            }

            constexpr auto operator ()(this const error_reporter self) -> void {
                self._report_error();
            }
        };

    }

    export constexpr auto expect(const bool result, const impl::error_reporter report_error = {}) -> void {
        if (not result) {
            report_error();

            std::exit(EXIT_FAILURE);
        }
    }

    export template<std::meta::info Namespace = ^^::>
    requires (is_namespace(Namespace))
    constexpr auto test_all() -> void {
        static constexpr auto Tests = std::define_static_array(
            impl::collect_tests(Namespace)
        );

        #if defined(PAK_TEST_CONSTEVAL) and PAK_TEST_CONSTEVAL

        consteval {
            for (const auto test : Tests) {
                test();
            }
        }

        #endif

        for (const auto test : Tests) {
            test();
        }
    }

}
