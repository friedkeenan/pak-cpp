import pak.test;

[[=pak::test.exclude_runtime()]]
consteval auto test_conversion() -> void {
    const pak::proto_type type = pak::uint8;

    pak::expect(type.constant() == std::meta::reflect_constant(pak::uint8));
}

[[=pak::test.exclude_runtime()]]
consteval auto test_from_meta_info() -> void {
    const auto type = pak::proto_type(^^pak::uint8);

    pak::expect(type.constant() == std::meta::reflect_constant(pak::uint8));
}

[[=pak::test.exclude_runtime()]]
consteval auto test_construct() -> void {
    using ArrayType = pak::types::fixed_size_array<
        std::remove_const_t<decltype(pak::uint8)>, 4
    >;

    const auto type = pak::proto_type::construct(
        ^^ArrayType, {^^pak::uint8}
    );

    pak::expect(type.constant() == std::meta::reflect_constant(
        ArrayType(pak::uint8)
    ));
}

struct custom_error {};

template<typename T>
struct deduced_data_type : pak::data_type_interface<deduced_data_type<T>> {
    using value_type = T;

    static auto unpack_impl(auto &) -> pak::expected<T, custom_error>;

    static auto pack_impl(auto &, const T &) -> pak::expected<void, custom_error>;
};

deduced_data_type() -> deduced_data_type<int>;

[[=pak::test.exclude_runtime()]]
consteval auto test_construct_with_deduction() -> void {
    const auto type = pak::proto_type::construct(
        ^^deduced_data_type, {}
    );

    pak::expect(type_of(type.constant()) == ^^const deduced_data_type<int>);
}

[[=pak::test.exclude_runtime()]]
consteval auto test_type_of() -> void {
    const pak::proto_type type = pak::uint8;

    pak::expect(type.type_of() == remove_const(^^decltype(pak::uint8)));
}

[[=pak::test.exclude_runtime()]]
consteval auto test_static_size() -> void {
    const pak::proto_type uint8 = pak::uint8;

    pak::expect(uint8.has_static_size());
    pak::expect(uint8.static_size() == 1);

    const pak::proto_type deduced = deduced_data_type();

    pak::expect(not deduced.has_static_size());
}

[[=pak::test.exclude_runtime()]]
consteval auto test_value_type() -> void {
    const pak::proto_type uint8 = pak::uint8;

    pak::expect(uint8.value_type() == ^^typename std::uint_least8_t);
}

[[=pak::test.exclude_runtime()]]
consteval auto test_unpack_result() -> void {
    const pak::proto_type deduced = deduced_data_type();

    const auto result = deduced.unpack_result(^^pak::fill_reader);

    pak::expect(result == ^^pak::expected<
        int, custom_error
    >);
}

[[=pak::test.exclude_runtime()]]
consteval auto test_rebind_unpack_result() -> void {
    const pak::proto_type deduced = deduced_data_type();

    const auto result = deduced.rebind_unpack_result(^^pak::fill_reader)
        .with_added_errors({^^int})
        .build();

    pak::expect(result == ^^pak::expected<
        int, custom_error, int
    >);
}

[[=pak::test.exclude_runtime()]]
consteval auto test_pack_result() -> void {
    const pak::proto_type deduced = deduced_data_type();

    const auto result = deduced.pack_result(^^pak::void_writer);

    pak::expect(result == ^^pak::expected<
        void, custom_error
    >);
}

[[=pak::test.exclude_runtime()]]
consteval auto test_rebind_pack_result() -> void {
    const pak::proto_type deduced = deduced_data_type();

    const auto result = deduced.rebind_pack_result(^^pak::void_writer)
        .with_added_errors({^^int})
        .build();

    pak::expect(result == ^^pak::expected<
        void, custom_error, int
    >);
}

[[=pak::test.exclude_runtime()]]
consteval auto test_is() -> void {
    const pak::proto_type uint8 = pak::uint8;

    pak::expect(uint8.is(remove_cv(^^decltype(pak::uint8))));

    pak::expect(uint8.is(^^pak::types::integer));
}

[[=pak::test.exclude_runtime()]]
consteval auto test_fixed_size_index() -> void {
    const pak::proto_type uint8 = pak::uint8;

    pak::expect(uint8[4].constant() == std::meta::reflect_constant(
        pak::types::fixed_size_array<
            std::remove_cv_t<decltype(pak::uint8)>,
            4
        >(pak::uint8)
    ));
}

[[=pak::test.exclude_runtime()]]
consteval auto test_prefixed_index() -> void {
    const pak::proto_type uint8 = pak::uint8;

    pak::expect(uint8[pak::uint16].constant() == std::meta::reflect_constant(
        pak::types::prefixed_array(
            pak::uint8,
            pak::uint16
        )
    ));
}

[[=pak::test.exclude_runtime()]]
consteval auto test_unbounded_index() -> void {
    const pak::proto_type uint8 = pak::uint8;

    pak::expect(uint8[].constant() == std::meta::reflect_constant(
        pak::types::unbounded_array(
            pak::uint8
        )
    ));
}

[[=pak::test.exclude_runtime()]]
consteval auto test_with_container_prefixed_array() -> void {
    const pak::proto_type uint8 = pak::uint8;

    const auto uint8_array = uint8[pak::uint16];

    const auto specified_container = uint8_array.with_container(
        ^^std::list<std::uint_least8_t>
    );

    pak::expect(specified_container.constant() == std::meta::reflect_constant(
        pak::types::prefixed_array<
            std::remove_cv_t<decltype(pak::uint8)>,
            std::remove_cv_t<decltype(pak::uint16)>,

            std::list<std::uint_least8_t>
        >(
            pak::uint8,
            pak::uint16
        )
    ));
}

[[=pak::test.exclude_runtime()]]
consteval auto test_with_container_unbounded_array() -> void {
    const pak::proto_type uint8 = pak::uint8;

    const auto uint8_array = uint8[];

    const auto specified_container = uint8_array.with_container(
        ^^std::list<std::uint_least8_t>
    );

    pak::expect(specified_container.constant() == std::meta::reflect_constant(
        pak::types::unbounded_array<
            std::remove_cv_t<decltype(pak::uint8)>,

            std::list<std::uint_least8_t>
        >(
            pak::uint8
        )
    ));
}

[[=pak::test.exclude_runtime()]]
consteval auto test_equality() -> void {
    pak::expect(pak::uint8 == pak::uint8);
    pak::expect(pak::uint8 == pak::proto_type(pak::uint8));

    pak::expect(pak::uint8 != pak::uint16);
    pak::expect(pak::uint8 != pak::uint8[]);
    pak::expect(pak::uint8 != pak::proto_type(pak::uint16));

    pak::expect(pak::uint8[] != pak::uint16[]);

    pak::expect(pak::proto_type(pak::uint8) == pak::proto_type(pak::uint8));
    pak::expect(pak::proto_type(pak::uint8) != pak::proto_type(pak::uint16));
}

int main() {
    pak::test_all();
}
