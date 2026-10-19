import pak.test;

[[=pak::test]]
constexpr auto test_uint8_array() -> void {
    static constexpr auto Array = pak::uint8[];

    pak::test_data_type(Array, {
        {{0, 1, 2}, pak::bytes{0x00, 0x01, 0x02}},
        {{3, 4},    pak::bytes{0x03, 0x04}},
        {{5},       pak::bytes{0x05}},
        {{},        pak::bytes{}}
    }).with_info({
        .static_size = std::nullopt
    });
}

[[=pak::test]]
constexpr auto test_specify_container() -> void {
    static constexpr auto Array = [:
        pak::uint8[]
            .with_container(^^std::inplace_vector<std::uint_least8_t, 3>)
            .constant()
    :];

    static_assert(std::same_as<
        decltype(Array),

        const pak::types::unbounded_array<
            std::remove_cv_t<decltype(pak::uint8)>,

            std::inplace_vector<std::uint_least8_t, 3>
        >
    >);

    pak::test_data_type(Array, {
        {{0, 1, 2}, pak::bytes{0x00, 0x01, 0x02}}
    }).with_info({
        .static_size = std::nullopt
    });
}

[[=pak::test]]
constexpr auto test_specify_deduced_container() -> void {
    static constexpr auto Array = [:
        pak::uint8[]
            .with_container(^^std::vector)
            .constant()
    :];

    pak::test_data_type(Array, {
        {{0, 1, 2}, pak::bytes{0x00, 0x01, 0x02}}
    }).with_info({
        .static_size = std::nullopt
    });
}

[[=pak::test]]
constexpr auto test_exceeded_max_size_error() -> void {
    static constexpr auto Array = [:
        pak::uint8[]
            .with_container(^^std::inplace_vector<std::uint_least8_t, 3>)
            .constant()
    :];

    const auto bytes = pak::bytes{
        /* One more byte than the container can hold. */
        0x00, 0x01, 0x02, 0x03
    };

    auto reader = bytes.reader();

    pak::expect_error(Array.unpack(reader))
        .is(pak::error::array_exceeded_max_size{});

    /* Unpacking only read up to the max size of the container. */
    pak::expect(reader.remaining_bytes() == 1);
}

[[=pak::test]]
constexpr auto test_incomplete_element_error() -> void {
    static constexpr auto Array = pak::uint16[];

    const auto bytes = pak::bytes{
        0x01, 0x00,
        0x02, 0x00,

        /* This last 'pak::uint16' has insufficient data. */
        0x03
    };

    auto reader = bytes.reader();

    pak::expect_error(Array.unpack(reader))
        .is(pak::error::partial_read{
            /* Only one byte of the two needed was able to be read. */
            .num_bytes_read = 1
        });
}

[[=pak::test.exclude_consteval()]]
auto test_flat_map() -> void {
    static constexpr auto Map = [:
        pak::paired(pak::uint8, pak::uint8)[]
            .with_container(^^std::flat_map)
            .constant()
    :];

    using Pair = std::pair<std::uint_least8_t, std::uint_least8_t>;

    pak::test_data_type(Map, {
        {{}, pak::bytes{}},

        {
            {
                Pair{1, 2},
                Pair{3, 4}
            },

            pak::bytes{
                0x01, 0x02,
                0x03, 0x04
            }
        }
    }).with_info({
        .static_size = std::nullopt
    });
}

int main() {
    pak::test_all();
}
