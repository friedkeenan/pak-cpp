#include <climits>

import pak.test;

#if defined(__STDCPP_FLOAT32_T__) and CHAR_BIT == 8

[[=pak::test]]
constexpr auto test_float32() -> void {
    pak::test_data_type(pak::float32, {
        /* Normal numbers. */
        {1.0f32,  pak::bytes{0x00, 0x00, 0x80, 0x3F}},
        {-1.0f32, pak::bytes{0x00, 0x00, 0x80, 0xBF}},

        /* Max and min normal numbers. */
        { (2.0f32 - 0x1p-23f32) * 0x1p127f32, pak::bytes{0xFF, 0xFF, 0x7F, 0x7F}},
        {-(2.0f32 - 0x1p-23f32) * 0x1p127f32, pak::bytes{0xFF, 0xFF, 0x7F, 0xFF}},

        /* Smallest positive normal. */
        {0x1p-126f32, pak::bytes{0x00, 0x00, 0x80, 0x00}},

        /* Smallest positive subnormal. */
        {0x1p-149f32, pak::bytes{0x01, 0x00, 0x00, 0x00}},

        /* Zero. */
        {0.0f32,  pak::bytes{0x00, 0x00, 0x00, 0x00}},
        {-0.0f32, pak::bytes{0x00, 0x00, 0x00, 0x80}},

        /* Infinities. */
        {std::numeric_limits<std::float32_t>::infinity(),  pak::bytes{0x00, 0x00, 0x80, 0x7F}},
        {-std::numeric_limits<std::float32_t>::infinity(), pak::bytes{0x00, 0x00, 0x80, 0xFF}}
    }).with_info({
        .static_size = 4
    });

    /* NaN cannot be tested with equality. */
    const auto bytes = pak::bytes{0x01, 0x00, 0x80, 0x7F};
    auto reader = bytes.reader();

    const auto unpacked = pak::float32.unpack(reader);

    pak::expect(unpacked.has_value());
    pak::expect(std::isnan(*unpacked));

    pak::expect(pak::float32.endian() == std::endian::little);
}

[[=pak::test]]
constexpr auto test_float32_big_endian() -> void {
    pak::test_data_type(pak::float32.big_endian(), {
        /* Normal numbers. */
        {1.0f32,  pak::bytes{0x3F, 0x80, 0x00, 0x00}},
        {-1.0f32, pak::bytes{0xBF, 0x80, 0x00, 0x00}},

        /* Max and min normal numbers. */
        { (2.0f32 - 0x1p-23f32) * 0x1p127f32, pak::bytes{0x7F, 0x7F, 0xFF, 0xFF}},
        {-(2.0f32 - 0x1p-23f32) * 0x1p127f32, pak::bytes{0xFF, 0x7F, 0xFF, 0xFF}},

        /* Smallest positive normal. */
        {0x1p-126f32, pak::bytes{0x00, 0x80, 0x00, 0x00}},

        /* Smallest positive subnormal. */
        {0x1p-149f32, pak::bytes{0x00, 0x00, 0x00, 0x01}},

        /* Zero. */
        {0.0f32,  pak::bytes{0x00, 0x00, 0x00, 0x00}},
        {-0.0f32, pak::bytes{0x80, 0x00, 0x00, 0x00}},

        /* Infinities. */
        {std::numeric_limits<std::float32_t>::infinity(),  pak::bytes{0x7F, 0x80, 0x00, 0x00}},
        {-std::numeric_limits<std::float32_t>::infinity(), pak::bytes{0xFF, 0x80, 0x00, 0x00}}
    }).with_info({
        .static_size = 4
    });

    /* NaN cannot be tested with equality. */
    const auto bytes = pak::bytes{0x7F, 0x80, 0x00, 0x01};
    auto reader = bytes.reader();

    const auto unpacked = pak::float32.big_endian().unpack(reader);

    pak::expect(unpacked.has_value());
    pak::expect(std::isnan(*unpacked));

    pak::expect(pak::float32.big_endian().endian() == std::endian::big);
}

#endif

#if defined(__STDCPP_FLOAT64_T__) and CHAR_BIT == 8

[[=pak::test]]
constexpr auto test_float64() -> void {
    pak::test_data_type(pak::float64, {
        /* Normal numbers. */
        {1.0f64,  pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF0, 0x3F}},
        {-1.0f64, pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF0, 0xBF}},

        /* Max and min normal numbers. */
        { (2.0f64 - 0x1p-52f64) * 0x1p1023f64, pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xEF, 0x7F}},
        {-(2.0f64 - 0x1p-52f64) * 0x1p1023f64, pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xEF, 0xFF}},

        /* Smallest positive normal. */
        {0x1p-1022f64, pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00}},

        /* Smallest positive subnormal. */
        {0x1p-1074f64, pak::bytes{0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},

        /* Zero. */
        {0.0f64,  pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {-0.0f64, pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80}},

        /* Infinities. */
        {std::numeric_limits<std::float64_t>::infinity(),  pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF0, 0x7F}},
        {-std::numeric_limits<std::float64_t>::infinity(), pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF0, 0xFF}}
    }).with_info({
        .static_size = 8
    });

    /* NaN cannot be tested with equality. */
    const auto bytes = pak::bytes{0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF0, 0x7F};
    auto reader = bytes.reader();

    const auto unpacked = pak::float64.unpack(reader);

    pak::expect(unpacked.has_value());
    pak::expect(std::isnan(*unpacked));

    pak::expect(pak::float64.endian() == std::endian::little);
}

[[=pak::test]]
constexpr auto test_float64_big_endian() -> void {
    pak::test_data_type(pak::float64.big_endian(), {
        /* Normal numbers. */
        {1.0f64,  pak::bytes{0x3F, 0xF0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {-1.0f64, pak::bytes{0xBF, 0xF0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},

        /* Max and min normal numbers. */
        { (2.0f64 - 0x1p-52f64) * 0x1p1023f64, pak::bytes{0x7F, 0xEF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}},
        {-(2.0f64 - 0x1p-52f64) * 0x1p1023f64, pak::bytes{0xFF, 0xEF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}},

        /* Smallest positive normal. */
        {0x1p-1022f64, pak::bytes{0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},

        /* Smallest positive subnormal. */
        {0x1p-1074f64, pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01}},

        /* Zero. */
        {0.0f64,  pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {-0.0f64, pak::bytes{0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},

        /* Infinities. */
        {std::numeric_limits<std::float64_t>::infinity(),  pak::bytes{0x7F, 0xF0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {-std::numeric_limits<std::float64_t>::infinity(), pak::bytes{0xFF, 0xF0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}}
    }).with_info({
        .static_size = 8
    });

    /* NaN cannot be tested with equality. */
    const auto bytes = pak::bytes{0x7F, 0xF0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01};
    auto reader = bytes.reader();

    const auto unpacked = pak::float64.big_endian().unpack(reader);

    pak::expect(unpacked.has_value());
    pak::expect(std::isnan(*unpacked));

    pak::expect(pak::float64.big_endian().endian() == std::endian::big);
}

#endif

int main() {
    pak::test_all();
}
