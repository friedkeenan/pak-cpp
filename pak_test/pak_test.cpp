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

        struct test_t {
            bool is_consteval = true;
            bool is_runtime   = true;

            consteval auto exclude_runtime(this test_t self) -> test_t {
                return {
                    .is_consteval = self.is_consteval,
                    .is_runtime   = false
                };
            }

            consteval auto exclude_consteval(this test_t self) -> test_t {
                return {
                    .is_consteval = false,
                    .is_runtime   = self.is_runtime
                };
            }
        };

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

        consteval auto annotation_of_type(std::meta::info entity, std::meta::info type) -> std::optional<std::meta::info> {
            if (not impl::can_annotate(entity)) {
                return std::nullopt;
            }

            for (const auto annotation : annotations_of_with_type(entity, type)) {
                return annotation;
            }

            return std::nullopt;
        }

        consteval auto is_test_function(std::meta::info entity) -> bool {
            return is_function(entity) and add_pointer(type_of(entity)) == dealias(^^impl::test_fn);
        }

        template<typename Pred>
        requires (std::predicate<Pred &, const impl::test_t &>)
        consteval auto collect_tests(std::meta::info ns, Pred pred) -> std::vector<std::meta::info> {
            auto tests = std::vector<std::meta::info>();

            for (const auto member : members_of(ns, std::meta::access_context::unchecked())) {
                const auto test_annotation = impl::annotation_of_type(member, ^^impl::test_t);
                if (not test_annotation.has_value()) {
                    if (has_identifier(member) and identifier_of(member).starts_with("test")) {
                        pak::const_error(
                            std::string("Entity '") + display_string_of(member) + "' was "
                            "given a name starting with 'test' but was not annotated as "
                            "being a test function",

                            {member}
                        );
                    }

                    continue;
                }

                if (not impl::is_test_function(member)) {
                    pak::const_error(
                        std::string("Entity '") + display_string_of(member) + "' was "
                        "annotated as a test function but is not suitable as a test function",

                        {member}
                    );
                }

                if (not has_identifier(member) or not identifier_of(member).starts_with("test")) {
                    pak::const_error(
                        std::string("Test function '") + display_string_of(member) + "' was "
                        "not given a name starting with 'test'",

                        {member}
                    );
                }

                const auto test_info = extract<impl::test_t>(*test_annotation);

                if (std::invoke(pred, test_info)) {
                    tests.push_back(member);
                }
            }

            return tests;
        }

    }

    export constexpr inline auto test = impl::test_t{};

    export template<std::meta::info Namespace = ^^::>
    requires (is_namespace(Namespace))
    constexpr auto test_all() -> void {
        #if defined(PAK_TEST_CONSTEVAL) and PAK_TEST_CONSTEVAL

        consteval {
            const auto consteval_tests = impl::collect_tests(Namespace, [](auto info) {
                return info.is_consteval;
            });

            for (const auto test : consteval_tests) {
                extract<impl::test_fn>(test)();
            }
        }

        #endif

        static constexpr auto RuntimeTests = std::define_static_array(
            impl::collect_tests(Namespace, [](auto info) {
                return info.is_runtime;
            })
        );

        template for (constexpr auto Test : RuntimeTests) {
            [: Test :]();
        }
    }

    namespace impl {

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

        /*
            Having this information in the
            template parameters makes the
            compiler diagnostic better.
        */
        template<auto &Test, auto &Msg, auto &File, std::uint_least32_t Line>
        auto report_error_consteval() -> void;

        [[noreturn]]
        auto report_error_runtime(std::string_view message, std::string_view test_name, std::source_location loc) -> void {
            fmt::println(
                "{}: In test '{}' [at {}:{}]: {}",

                fmt::styled("ERROR",
                    fmt::emphasis::bold |
                    fmt::fg(fmt::color::red)
                ),

                fmt::styled(test_name,
                    fmt::fg(fmt::color::red)
                ),

                fmt::styled(loc.file_name(),
                    fmt::fg(fmt::color::golden_rod)
                ),

                fmt::styled(loc.line(),
                    fmt::fg(fmt::color::aqua)
                ),

                message
            );

            std::exit(EXIT_FAILURE);
        }

        struct error_reporter {
            std::string_view     _test_name;
            std::source_location _loc;

            consteval error_reporter(std::meta::info test = impl::current_test(), std::source_location loc = std::source_location::current())
            :
                _test_name(identifier_of(test)),
                _loc(loc)
            {}

            [[noreturn]]
            constexpr auto operator ()(this const error_reporter self, const std::string_view message) -> void {
                if consteval {
                    /*
                        During consteval, we pack the error
                        information into template args to
                        pass to 'impl::report_error_consteval',
                        and then call the resulting function.

                        When we call that function, the evaluation
                        will abort, with helpful diagnostics,
                        similarly to how 'pak::const_error' works.
                    */

                    using consteval_reporter_fn = auto (*)() -> void;

                    const auto consteval_reporter = extract<consteval_reporter_fn>(substitute(
                        ^^impl::report_error_consteval, {
                            std::meta::reflect_constant_string(self._test_name),
                            std::meta::reflect_constant_string(message),
                            std::meta::reflect_constant_string(std::string_view(self._loc.file_name())),
                            std::meta::reflect_constant(self._loc.line())
                        }
                    ));

                    /* NOTE: Calling this will abort the constant evaluation. */
                    consteval_reporter();
                } else {
                    impl::report_error_runtime(message, self._test_name, self._loc);
                }
            }
        };

    }

    export constexpr auto expect(
        const bool result,
        std::string_view message = "Expectation failed",

        const impl::error_reporter report_error = {}
    ) -> void {
        if (not result) {
            report_error(message);
        }
    }

    namespace impl {

        template<typename... Errors>
        struct [[nodiscard]] error_tester {
            pak::variant<const Errors &...> _error;

            template<typename Other>
            constexpr auto is(
                this const error_tester &self,
                const Other &other,

                const impl::error_reporter report_error = {}
            ) -> void {
                if constexpr (sizeof...(Errors) <= 0) {
                    /*
                        NOTE: This should never actually occur,
                        but I prefer handling it here anyways.
                    */
                    report_error("There was no error to be equal to");
                } else {
                    self._error.visit([&](const auto &error) {
                        if constexpr (not std::same_as<decltype(error), decltype(other)>) {
                            report_error("A different error alternative occurred than what was expected");
                        } else {
                            if (error != other) {
                                report_error("The error object did not equal the expected error object");
                            }
                        }
                    });
                }
            }
        };

    }

    export template<typename Value, typename... Errors>
    constexpr auto expect_error(
        const pak::expected<Value, Errors...> &result,

        const impl::error_reporter report_error = {}
    ) -> impl::error_tester<Errors...> {
        if (result.has_value()) {
            report_error("The result did not hold an error");
        }

        return {result.error_unchecked()};
    }

    #if defined(__cpp_exceptions)

    export template<typename Exception, std::invocable F>
    constexpr auto expect_throws(F &&f, const impl::error_reporter report_error = {}) -> void {
        try {
            std::invoke(std::forward<F>(f));
        } catch (const Exception &) {
            /* The expectation was proved. */

            return;
        }

        report_error(
            std::string("An exception of type '") + display_string_of(^^Exception) + "' was not thrown"
        );
    }

    export template<
        typename Exception,
        std::equality_comparable_with<Exception> Check = Exception,
        std::invocable F
    >
    constexpr auto expect_throws(const Check &check, F &&f, const impl::error_reporter report_error = {}) -> void {
        try {
            std::invoke(std::forward<F>(f));
        } catch (const Exception &exception) {
            if (exception == check) {
                /* The expectation was proved. */

                return;
            }

            report_error(
                std::string("An exception of type '") + display_string_of(^^Exception) + "' was thrown, "
                "but it was not equal to the provided value"
            );
        }

        report_error(
            std::string("An exception of type '") + display_string_of(^^Exception) + "' was not thrown"
        );
    }

    #else

    export template<typename...>
    auto expect_throws(auto &&...) -> void = delete("Throwing cannot be checked when exceptions are disabled");

    #endif

    namespace impl {

        template<typename T>
        concept byteable = std::same_as<T, int> or (
            std::is_array_v<T> and std::same_as<std::remove_extent_t<T>, char8_t>
        );

        template<impl::byteable... Pieces>
        constexpr inline std::size_t byte_pieces_size = (0uz + ... + []() {
            if (std::same_as<Pieces, int>) {
                return 1uz;
            }

            return std::extent_v<Pieces> - 1;
        }());

    }

    export template<std::size_t NumBytes>
    struct bytes {
        using _storage = std::array<pak::byte, NumBytes>;

        _storage _bytes;

        static consteval auto _check_byte(const auto byte) -> void {
            if (byte > 0xFF or byte < 0) {
                pak::const_error(
                    "Provided byte value is outside the 8-bit bounds",

                    {std::meta::reflect_constant(byte)}
                );
            }
        }

        template<impl::byteable... Pieces>
        requires (impl::byte_pieces_size<Pieces...> == NumBytes)
        consteval explicit bytes(const Pieces &... pieces) {
            auto it = this->_bytes.begin();

            template for (const auto &piece : {pieces...}) {
                if constexpr (std::same_as<decltype(piece), const int &>) {
                    _check_byte(piece);

                    *it = static_cast<pak::byte>(piece);
                    ++it;
                } else {
                    for (const auto byte_char : std::u8string_view(piece)) {
                        _check_byte(byte_char);

                        *it = static_cast<pak::byte>(byte_char);
                        ++it;
                    }
                }
            }
        }

        constexpr auto reader(this const bytes &self) -> auto {
            /*
                We convert our underlying array to
                a dynamic-extent span so the iterator
                type does not depend on the number of bytes.
            */
            return pak::range_reader(std::span<const pak::byte>(self._bytes));
        }

        constexpr explicit(false) operator std::span<const pak::byte>(this const bytes &self) {
            return self._bytes;
        }

        template<typename R>
        requires (
            std::indirectly_comparable<
                typename _storage::const_iterator,
                std::ranges::iterator_t<R>,

                std::ranges::equal_to
            >
        )
        friend constexpr auto operator ==(const bytes &lhs, R &&rhs) -> bool {
            return std::ranges::equal(lhs._bytes, std::forward<R>(rhs));
        }
    };

    template<impl::byteable... Pieces>
    bytes(const Pieces &...) -> bytes<impl::byte_pieces_size<Pieces...>>;

    namespace impl {

        template<typename T>
        requires (not std::convertible_to<T, impl::error_reporter>)
        struct with_reporter {
            T _obj;
            impl::error_reporter _report_error;

            template<std::convertible_to<T> Other>
            requires (not std::same_as<std::remove_cvref_t<Other>, with_reporter>)
            constexpr explicit(false) with_reporter(
                Other &&other,
                const impl::error_reporter report_error = {}
            )
            :
                _obj(std::forward<Other>(other)),
                _report_error(report_error)
            {}

            constexpr explicit(false) with_reporter(const impl::error_reporter report_error = {})
                requires (std::is_default_constructible_v<T>)
            :
                _obj(),
                _report_error(report_error)
            {}
        };

        template<typename Value>
        struct serialize_test_case {
            Value _value;

            /*
                NOTE: In order to get the correct
                line number reported for an error,
                we utilize this funny little implicit
                conversion facility which grabs the
                appropriate error reporter upon
                construction.

                I would rather have the error reporter
                just as another member here, but
                it ends up reporting the incorrect line.
            */
            impl::with_reporter<std::span<const pak::byte>> _bytes;

            constexpr auto bytes(this const serialize_test_case &self) -> std::span<const pak::byte> {
                return self._bytes._obj;
            }

            constexpr auto reader(this const serialize_test_case &self) -> auto {
                return pak::range_reader(self.bytes());
            }

            constexpr auto report_error(this const serialize_test_case &self, std::string_view message) -> void {
                self._bytes._report_error(message);
            }
        };

        template<typename T>
        struct specified_optional {
            std::optional<T> _underlying;

            specified_optional() = delete("This optional must be explicitly specified");

            template<std::convertible_to<std::optional<T>> Other>
            constexpr explicit(false) specified_optional(Other &&other)
            :
                _underlying(std::forward<Other>(other))
            {}

            constexpr auto has_value(this const specified_optional &self) -> bool {
                return self._underlying.has_value();
            }

            constexpr auto operator *(this const specified_optional &self) -> decltype(auto) {
                return *self._underlying;
            }
        };

        struct data_type_info {
            impl::specified_optional<std::size_t> static_size;
        };

        template<pak::data_type Type>
        struct [[nodiscard]] data_type_info_tester {
            const Type &type;

            constexpr auto with_info(
                this const data_type_info_tester &self,
                const impl::data_type_info info,

                impl::error_reporter report_error = {}
            ) -> void {
                if constexpr (Type::has_static_size()) {
                    if (not info.static_size.has_value()) {
                        report_error("The type was expected to not have a static size, but did have one");
                    }

                    if (*info.static_size != self.type.static_size()) {
                        report_error("The type had a different static size than was expected");
                    }
                } else {
                    if (info.static_size.has_value()) {
                        report_error("The type was expected to have a static size, but did not have one");
                    }
                }
            }
        };

    }

    export template<pak::data_type Type>
    requires (std::equality_comparable<typename Type::value_type>)
    constexpr auto test_data_type(
        const Type &type,
        std::initializer_list<impl::serialize_test_case<typename Type::value_type>> cases
    ) -> impl::data_type_info_tester<Type> {
        for (const auto &test_case : cases) {
            auto packed_bytes = std::vector<pak::byte>();
            auto writer       = pak::iterator_writer(std::back_inserter(packed_bytes));

            const auto pack_result = type.pack(writer, test_case._value);

            if (pack_result.has_error()) {
                test_case.report_error("Packing value encountered an error");
            }

            if (not std::ranges::equal(packed_bytes, test_case.bytes())) {
                test_case.report_error("Packed bytes did not equal expected bytes");
            }

            if constexpr (Type::has_static_size()) {
                if (test_case.bytes().size() != type.static_size()) {
                    test_case.report_error("The length of the byte data did not equal the static size of the type");
                }
            }

            auto reader = test_case.reader();

            const auto unpack_result = type.unpack(reader);
            if (unpack_result.has_error()) {
                test_case.report_error("Unpacking encountered an error");
            }

            if (*unpack_result != test_case._value) {
                test_case.report_error("Unpacked value did not equal expected value");
            }

            if (not reader.is_at_end()) {
                test_case.report_error("Not all expected bytes were consumed when unpacking");
            }
        }

        return impl::data_type_info_tester{type};
    }

    /*
        A writer which writes to nothing.

        Useful for testing certain packing
        logic unrelated to the resulting bytes,
        such as checking value ranges and
        other errors related to semantics.
    */
    export struct void_writer : pak::writer_interface<void_writer> {
        static constexpr auto write_exactly_impl(std::span<const pak::byte>) -> pak::expected<void> {
            return {};
        }
    };

    /*
        A reader which just reads the
        specified byte continuously.

        Useful for testing certain unpacking
        logic unrelated to the resulting bytes.
    */
    export struct fill_reader : pak::reader_interface<fill_reader> {
        pak::byte _byte;

        constexpr explicit fill_reader(pak::byte byte)
        :
            _byte(byte)
        {}

        constexpr auto read_exactly_impl(this const fill_reader self, const std::span<pak::byte> output) -> pak::expected<void> {
            std::ranges::fill(output, self._byte);

            return {};
        }
    };

}
