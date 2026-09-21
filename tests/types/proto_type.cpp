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

template<typename T>
struct deduced_data_type : pak::data_type_interface<deduced_data_type<T>> {
    using value_type = T;

    static auto unpack_impl(auto &) -> pak::expected<T>;

    static auto pack_impl(auto &, const T &) -> pak::expected<void>;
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
consteval auto test_fixed_size_index() -> void {
    const pak::proto_type uint8 = pak::uint8;

    pak::expect(uint8[4].constant() == pak::uint8[4].constant());
}

int main() {
    pak::test_all();
}
