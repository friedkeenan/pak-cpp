import pak.test;

[[=pak::test]]
constexpr auto test_from_std_string() -> void {
    const std::string original = "Original string";

    const pak::zstring view = original;

    pak::expect(view.c_str() == original.c_str());
}

[[=pak::test.exclude_runtime()]]
consteval auto test_from_char_array() -> void {
    const char original[] = "Original string";

    pak::zstring view = original;

    pak::expect(view.c_str() == original + 0);

    const char intermediate_null[] = "Intermediate\0 null";

    view = intermediate_null;

    pak::expect(view.c_str() == intermediate_null + 0);
}

[[=pak::test]]
constexpr auto test_from_unsafe_length() -> void {
    const char *original = "Original string";

    const auto view = pak::zstring(pak::unsafe_length, original);

    pak::expect(view.c_str() == original);
}

[[=pak::test]]
constexpr auto test_to_string_view() -> void {
    const std::string original = "Original string";

    const pak::zstring terminated_view = original;

    const std::string_view sized_view = terminated_view;

    pak::expect(sized_view.data() == original.data());
}

int main() {
    pak::test_all();
}
