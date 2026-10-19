import pak.test;

[[=pak::test]]
constexpr auto test_uint8_array() -> void {
    static constexpr auto Array = [:
        pak::uint8[pak::uint16].constant()
    :];

    pak::test_data_type(Array, {
        {{0, 1, 2}, pak::bytes{0x03, 0x00, 0x00, 0x01, 0x02}},
        {{3, 4},    pak::bytes{0x02, 0x00, 0x03, 0x04}},
        {{5},       pak::bytes{0x01, 0x00, 0x05}},
        {{},        pak::bytes{0x00, 0x00}}
    }).with_info({
        .static_size = std::nullopt
    });
}

[[=pak::test]]
constexpr auto test_specify_container() -> void {
    static constexpr auto Array = [:
        pak::uint8[pak::uint16]
            .with_container(^^std::inplace_vector<std::uint_least8_t, 3>)
            .constant()
    :];

    static_assert(std::same_as<
        decltype(Array),

        const pak::types::prefixed_array<
            std::remove_cv_t<decltype(pak::uint8)>,
            std::remove_cv_t<decltype(pak::uint16)>,

            std::inplace_vector<std::uint_least8_t, 3>
        >
    >);

    pak::test_data_type(Array, {
        {{0, 1, 2}, pak::bytes{0x03, 0x00, 0x00, 0x01, 0x02}}
    }).with_info({
        .static_size = std::nullopt
    });
}

[[=pak::test]]
constexpr auto test_specify_deduced_container() -> void {
    static constexpr auto Array = [:
        pak::uint8[pak::uint16]
            .with_container(^^std::vector)
            .constant()
    :];

    pak::test_data_type(Array, {
        {{0, 1, 2}, pak::bytes{0x03, 0x00, 0x00, 0x01, 0x02}}
    }).with_info({
        .static_size = std::nullopt
    });
}

[[=pak::test]]
constexpr auto test_negative_size_error() -> void {
    static constexpr auto Array = [:
        pak::uint8[pak::int16].constant()
    :];

    const auto bytes = pak::bytes{
        /* '-1' as a 'pak::int16'. */
        0xFF, 0xFF,

        0x00, 0x1, 0x02
    };

    auto reader = bytes.reader();

    pak::expect_error(Array.unpack(reader))
        .is(pak::error::negative_size_requested{});

    /* None of the element data was read. */
    pak::expect(reader.remaining_bytes() == 3);
}

[[=pak::test]]
constexpr auto test_exceeded_max_size_error() -> void {
    static constexpr auto Array = [:
        pak::uint8[pak::uint16]
            .with_container(^^std::inplace_vector<std::uint_least8_t, 3>)
            .constant()
    :];

    const auto bytes = pak::bytes{
        /* '4' as a 'pak::uint16'. */
        0x04, 0x00,

        0x00, 0x01, 0x02, 0x03
    };

    auto reader = bytes.reader();

    pak::expect_error(Array.unpack(reader))
        .is(pak::error::array_exceeded_max_size{});

    /* None of the element data was read. */
    pak::expect(reader.remaining_bytes() == 4);
}

[[=pak::test]]
constexpr auto test_not_enough_elements_error() -> void {
    static constexpr auto Array = [:
        pak::uint16[pak::uint8].constant()
    :];

    const auto bytes = pak::bytes{
        /* '3' as a 'pak::uint8'. */
        0x03,

        0x00, 0x00, 0x01
    };

    auto reader = bytes.reader();

    pak::expect_error(Array.unpack(reader))
        .is(pak::error::partial_read{
            /*
                The partial read refers only to
                one read call, which receives
                only 1 byte of the 2 needed.
            */
            .num_bytes_read = 1
        });
}

[[=pak::test]]
constexpr auto test_container_too_large_error() -> void {
    static constexpr auto Array = [:
        pak::uint8[pak::int8].constant()
    :];

    static constexpr auto TooBigSize = static_cast<std::size_t>(
        static_cast<std::size_t>(
            std::numeric_limits<std::int_least8_t>::max()
        )

        + 1
    );

    /* A vector with an element count of 'TooBigSize'. */
    auto array = std::vector(TooBigSize, std::uint_least8_t{});

    auto writer = pak::void_writer{};

    pak::expect_error(Array.pack(writer, array))
        .is(pak::error::array_too_large_for_prefix{});
}

[[=pak::test.exclude_consteval()]]
auto test_flat_map() -> void {
    static constexpr auto Map = [:
        pak::paired(pak::uint8, pak::uint8)[pak::uint16]
            .with_container(^^std::flat_map)
            .constant()
    :];

    using Pair = std::pair<std::uint_least8_t, std::uint_least8_t>;

    pak::test_data_type(Map, {
        {{}, pak::bytes{0x00, 0x00}},

        {
            {
                Pair{1, 2},
                Pair{3, 4}
            },

            pak::bytes{
                0x02, 0x00,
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
