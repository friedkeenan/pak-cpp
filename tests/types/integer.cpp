import pak.test;

[[=pak::test]]
constexpr auto test_uint8() -> void {
    pak::test_data_type(pak::uint8, {
        {0,   pak::bytes{0x00}},
        {1,   pak::bytes{0x01}},
        {127, pak::bytes{0x7F}},
        {128, pak::bytes{0x80}},
        {255, pak::bytes{0xFF}},

        {42, pak::bytes{0x2A}}
    }).with_info({
        .static_size = 1
    });

    pak::expect(pak::uint8.is_within_value_range(255));
    pak::expect(pak::uint8.is_within_value_range(0));

    pak::expect(pak::uint8.endian() == std::endian::little);
}

[[=pak::test]]
constexpr auto test_uint8_big_endian() -> void {
    pak::test_data_type(pak::uint8.big_endian(), {
        {0,   pak::bytes{0x00}},
        {1,   pak::bytes{0x01}},
        {127, pak::bytes{0x7F}},
        {128, pak::bytes{0x80}},
        {255, pak::bytes{0xFF}},

        {42, pak::bytes{0x2A}}
    }).with_info({
        .static_size = 1
    });

    pak::expect(pak::uint8.big_endian().is_within_value_range(255));
    pak::expect(pak::uint8.big_endian().is_within_value_range(0));

    pak::expect(pak::uint8.big_endian().endian() == std::endian::big);
}

[[=pak::test]]
constexpr auto test_int8() -> void {
    pak::test_data_type(pak::int8, {
        {0,   pak::bytes{0x00}},
        {1,   pak::bytes{0x01}},
        {127, pak::bytes{0x7F}},

        {-1,   pak::bytes{0xFF}},
        {-127, pak::bytes{0x81}},
        {-128, pak::bytes{0x80}},

        {42,  pak::bytes{0x2A}},
        {-42, pak::bytes{0xD6}}
    }).with_info({
        .static_size = 1
    });

    pak::expect(pak::int8.is_within_value_range(127));
    pak::expect(pak::int8.is_within_value_range(-128));

    pak::expect(pak::int8.endian() == std::endian::little);
}

[[=pak::test]]
constexpr auto test_int8_big_endian() -> void {
    pak::test_data_type(pak::int8.big_endian(), {
        {0,   pak::bytes{0x00}},
        {1,   pak::bytes{0x01}},
        {127, pak::bytes{0x7F}},

        {-1,   pak::bytes{0xFF}},
        {-127, pak::bytes{0x81}},
        {-128, pak::bytes{0x80}},

        {42,  pak::bytes{0x2A}},
        {-42, pak::bytes{0xD6}}
    }).with_info({
        .static_size = 1
    });

    pak::expect(pak::int8.big_endian().is_within_value_range(127));
    pak::expect(pak::int8.big_endian().is_within_value_range(-128));

    pak::expect(pak::int8.big_endian().endian() == std::endian::big);
}

[[=pak::test]]
constexpr auto test_uint16() -> void {
    pak::test_data_type(pak::uint16, {
        {0,     pak::bytes{0x00, 0x00}},
        {1,     pak::bytes{0x01, 0x00}},
        {127,   pak::bytes{0x7F, 0x00}},
        {128,   pak::bytes{0x80, 0x00}},
        {255,   pak::bytes{0xFF, 0x00}},
        {256,   pak::bytes{0x00, 0x01}},
        {32767, pak::bytes{0xFF, 0x7F}},
        {32768, pak::bytes{0x00, 0x80}},
        {65535, pak::bytes{0xFF, 0xFF}},

        {42, pak::bytes{0x2A, 0x00}}
    }).with_info({
        .static_size = 2
    });

    pak::expect(pak::uint16.is_within_value_range(65535));
    pak::expect(pak::uint16.is_within_value_range(0));

    pak::expect(pak::uint16.endian() == std::endian::little);
}

[[=pak::test]]
constexpr auto test_uint16_big_endian() -> void {
    pak::test_data_type(pak::uint16.big_endian(), {
        {0,     pak::bytes{0x00, 0x00}},
        {1,     pak::bytes{0x00, 0x01}},
        {127,   pak::bytes{0x00, 0x7F}},
        {128,   pak::bytes{0x00, 0x80}},
        {255,   pak::bytes{0x00, 0xFF}},
        {256,   pak::bytes{0x01, 0x00}},
        {32767, pak::bytes{0x7F, 0xFF}},
        {32768, pak::bytes{0x80, 0x00}},
        {65535, pak::bytes{0xFF, 0xFF}},

        {42, pak::bytes{0x00, 0x2A}}
    }).with_info({
        .static_size = 2
    });

    pak::expect(pak::uint16.big_endian().is_within_value_range(65535));
    pak::expect(pak::uint16.big_endian().is_within_value_range(0));

    pak::expect(pak::uint16.big_endian().endian() == std::endian::big);
}

[[=pak::test]]
constexpr auto test_int16() -> void {
    pak::test_data_type(pak::int16, {
        {0,     pak::bytes{0x00, 0x00}},
        {1,     pak::bytes{0x01, 0x00}},
        {127,   pak::bytes{0x7F, 0x00}},
        {128,   pak::bytes{0x80, 0x00}},
        {255,   pak::bytes{0xFF, 0x00}},
        {256,   pak::bytes{0x00, 0x01}},
        {32767, pak::bytes{0xFF, 0x7F}},

        {-1,     pak::bytes{0xFF, 0xFF}},
        {-127,   pak::bytes{0x81, 0xFF}},
        {-128,   pak::bytes{0x80, 0xFF}},
        {-255,   pak::bytes{0x01, 0xFF}},
        {-256,   pak::bytes{0x00, 0xFF}},
        {-32767, pak::bytes{0x01, 0x80}},
        {-32768, pak::bytes{0x00, 0x80}},

        {42,  pak::bytes{0x2A, 0x00}},
        {-42, pak::bytes{0xD6, 0xFF}}
    }).with_info({
        .static_size = 2
    });

    pak::expect(pak::int16.is_within_value_range(32767));
    pak::expect(pak::int16.is_within_value_range(-32768));

    pak::expect(pak::int16.endian() == std::endian::little);
}

[[=pak::test]]
constexpr auto test_int16_big_endian() -> void {
    pak::test_data_type(pak::int16.big_endian(), {
        {0,     pak::bytes{0x00, 0x00}},
        {1,     pak::bytes{0x00, 0x01}},
        {127,   pak::bytes{0x00, 0x7F}},
        {128,   pak::bytes{0x00, 0x80}},
        {255,   pak::bytes{0x00, 0xFF}},
        {256,   pak::bytes{0x01, 0x00}},
        {32767, pak::bytes{0x7F, 0xFF}},

        {-1,     pak::bytes{0xFF, 0xFF}},
        {-127,   pak::bytes{0xFF, 0x81}},
        {-128,   pak::bytes{0xFF, 0x80}},
        {-255,   pak::bytes{0xFF, 0x01}},
        {-256,   pak::bytes{0xFF, 0x00}},
        {-32767, pak::bytes{0x80, 0x01}},
        {-32768, pak::bytes{0x80, 0x00}},

        {42,  pak::bytes{0x00, 0x2A}},
        {-42, pak::bytes{0xFF, 0xD6}}
    }).with_info({
        .static_size = 2
    });

    pak::expect(pak::int16.big_endian().is_within_value_range(32767));
    pak::expect(pak::int16.big_endian().is_within_value_range(-32768));

    pak::expect(pak::int16.big_endian().endian() == std::endian::big);
}

[[=pak::test]]
constexpr auto test_uint32() -> void {
    pak::test_data_type(pak::uint32, {
        {0,          pak::bytes{0x00, 0x00, 0x00, 0x00}},
        {1,          pak::bytes{0x01, 0x00, 0x00, 0x00}},
        {127,        pak::bytes{0x7F, 0x00, 0x00, 0x00}},
        {128,        pak::bytes{0x80, 0x00, 0x00, 0x00}},
        {255,        pak::bytes{0xFF, 0x00, 0x00, 0x00}},
        {256,        pak::bytes{0x00, 0x01, 0x00, 0x00}},
        {32767,      pak::bytes{0xFF, 0x7F, 0x00, 0x00}},
        {32768,      pak::bytes{0x00, 0x80, 0x00, 0x00}},
        {65535,      pak::bytes{0xFF, 0xFF, 0x00, 0x00}},
        {65536,      pak::bytes{0x00, 0x00, 0x01, 0x00}},
        {2147483647, pak::bytes{0xFF, 0xFF, 0xFF, 0x7F}},
        {2147483648, pak::bytes{0x00, 0x00, 0x00, 0x80}},
        {4294967295, pak::bytes{0xFF, 0xFF, 0xFF, 0xFF}},

        {42, pak::bytes{0x2A, 0x00, 0x00, 0x00}}
    }).with_info({
        .static_size = 4
    });

    pak::expect(pak::uint32.is_within_value_range(4294967295));
    pak::expect(pak::uint32.is_within_value_range(0));

    pak::expect(pak::uint32.endian() == std::endian::little);
}

[[=pak::test]]
constexpr auto test_uint32_big_endian() -> void {
    pak::test_data_type(pak::uint32.big_endian(), {
        {0,          pak::bytes{0x00, 0x00, 0x00, 0x00}},
        {1,          pak::bytes{0x00, 0x00, 0x00, 0x01}},
        {127,        pak::bytes{0x00, 0x00, 0x00, 0x7F}},
        {128,        pak::bytes{0x00, 0x00, 0x00, 0x80}},
        {255,        pak::bytes{0x00, 0x00, 0x00, 0xFF}},
        {256,        pak::bytes{0x00, 0x00, 0x01, 0x00}},
        {32767,      pak::bytes{0x00, 0x00, 0x7F, 0xFF}},
        {32768,      pak::bytes{0x00, 0x00, 0x80, 0x00}},
        {65535,      pak::bytes{0x00, 0x00, 0xFF, 0xFF}},
        {65536,      pak::bytes{0x00, 0x01, 0x00, 0x00}},
        {2147483647, pak::bytes{0x7F, 0xFF, 0xFF, 0xFF}},
        {2147483648, pak::bytes{0x80, 0x00, 0x00, 0x00}},
        {4294967295, pak::bytes{0xFF, 0xFF, 0xFF, 0xFF}},

        {42, pak::bytes{0x00, 0x00, 0x00, 0x2A}}
    }).with_info({
        .static_size = 4
    });

    pak::expect(pak::uint32.big_endian().is_within_value_range(4294967295));
    pak::expect(pak::uint32.big_endian().is_within_value_range(0));

    pak::expect(pak::uint32.big_endian().endian() == std::endian::big);
}

[[=pak::test]]
constexpr auto test_int32() -> void {
    pak::test_data_type(pak::int32, {
        {0,          pak::bytes{0x00, 0x00, 0x00, 0x00}},
        {1,          pak::bytes{0x01, 0x00, 0x00, 0x00}},
        {127,        pak::bytes{0x7F, 0x00, 0x00, 0x00}},
        {128,        pak::bytes{0x80, 0x00, 0x00, 0x00}},
        {255,        pak::bytes{0xFF, 0x00, 0x00, 0x00}},
        {256,        pak::bytes{0x00, 0x01, 0x00, 0x00}},
        {32767,      pak::bytes{0xFF, 0x7F, 0x00, 0x00}},
        {32768,      pak::bytes{0x00, 0x80, 0x00, 0x00}},
        {65535,      pak::bytes{0xFF, 0xFF, 0x00, 0x00}},
        {65536,      pak::bytes{0x00, 0x00, 0x01, 0x00}},
        {2147483647, pak::bytes{0xFF, 0xFF, 0xFF, 0x7F}},

        {-1,          pak::bytes{0xFF, 0xFF, 0xFF, 0xFF}},
        {-127,        pak::bytes{0x81, 0xFF, 0xFF, 0xFF}},
        {-128,        pak::bytes{0x80, 0xFF, 0xFF, 0xFF}},
        {-255,        pak::bytes{0x01, 0xFF, 0xFF, 0xFF}},
        {-256,        pak::bytes{0x00, 0xFF, 0xFF, 0xFF}},
        {-32767,      pak::bytes{0x01, 0x80, 0xFF, 0xFF}},
        {-32768,      pak::bytes{0x00, 0x80, 0xFF, 0xFF}},
        {-65535,      pak::bytes{0x01, 0x00, 0xFF, 0xFF}},
        {-65536,      pak::bytes{0x00, 0x00, 0xFF, 0xFF}},
        {-2147483647, pak::bytes{0x01, 0x00, 0x00, 0x80}},
        {-2147483648, pak::bytes{0x00, 0x00, 0x00, 0x80}},

        {42,  pak::bytes{0x2A, 0x00, 0x00, 0x00}},
        {-42, pak::bytes{0xD6, 0xFF, 0xFF, 0xFF}}
    }).with_info({
        .static_size = 4
    });

    pak::expect(pak::int32.is_within_value_range(2147483647));
    pak::expect(pak::int32.is_within_value_range(-2147483648));

    pak::expect(pak::int32.endian() == std::endian::little);
}

[[=pak::test]]
constexpr auto test_int32_big_endian() -> void {
    pak::test_data_type(pak::int32.big_endian(), {
        {0,          pak::bytes{0x00, 0x00, 0x00, 0x00}},
        {1,          pak::bytes{0x00, 0x00, 0x00, 0x01}},
        {127,        pak::bytes{0x00, 0x00, 0x00, 0x7F}},
        {128,        pak::bytes{0x00, 0x00, 0x00, 0x80}},
        {255,        pak::bytes{0x00, 0x00, 0x00, 0xFF}},
        {256,        pak::bytes{0x00, 0x00, 0x01, 0x00}},
        {32767,      pak::bytes{0x00, 0x00, 0x7F, 0xFF}},
        {32768,      pak::bytes{0x00, 0x00, 0x80, 0x00}},
        {65535,      pak::bytes{0x00, 0x00, 0xFF, 0xFF}},
        {65536,      pak::bytes{0x00, 0x01, 0x00, 0x00}},
        {2147483647, pak::bytes{0x7F, 0xFF, 0xFF, 0xFF}},

        {-1,          pak::bytes{0xFF, 0xFF, 0xFF, 0xFF}},
        {-127,        pak::bytes{0xFF, 0xFF, 0xFF, 0x81}},
        {-128,        pak::bytes{0xFF, 0xFF, 0xFF, 0x80}},
        {-255,        pak::bytes{0xFF, 0xFF, 0xFF, 0x01}},
        {-256,        pak::bytes{0xFF, 0xFF, 0xFF, 0x00}},
        {-32767,      pak::bytes{0xFF, 0xFF, 0x80, 0x01}},
        {-32768,      pak::bytes{0xFF, 0xFF, 0x80, 0x00}},
        {-65535,      pak::bytes{0xFF, 0xFF, 0x00, 0x01}},
        {-65536,      pak::bytes{0xFF, 0xFF, 0x00, 0x00}},
        {-2147483647, pak::bytes{0x80, 0x00, 0x00, 0x01}},
        {-2147483648, pak::bytes{0x80, 0x00, 0x00, 0x00}},

        {42,  pak::bytes{0x00, 0x00, 0x00, 0x2A}},
        {-42, pak::bytes{0xFF, 0xFF, 0xFF, 0xD6}}
    }).with_info({
        .static_size = 4
    });

    pak::expect(pak::int32.big_endian().is_within_value_range(2147483647));
    pak::expect(pak::int32.big_endian().is_within_value_range(-2147483648));

    pak::expect(pak::int32.big_endian().endian() == std::endian::big);
}

[[=pak::test]]
constexpr auto test_uint64() -> void {
    pak::test_data_type(pak::uint64, {
        {0,                     pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {1,                     pak::bytes{0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {127,                   pak::bytes{0x7F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {128,                   pak::bytes{0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {255,                   pak::bytes{0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {256,                   pak::bytes{0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {32767,                 pak::bytes{0xFF, 0x7F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {32768,                 pak::bytes{0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {65535,                 pak::bytes{0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {65536,                 pak::bytes{0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {2147483647,            pak::bytes{0xFF, 0xFF, 0xFF, 0x7F, 0x00, 0x00, 0x00, 0x00}},
        {2147483648,            pak::bytes{0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00}},
        {4294967295,            pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00}},
        {4294967296,            pak::bytes{0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00}},
        {9223372036854775807,   pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x7F}},
        {9223372036854775808u,  pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80}},
        {18446744073709551615u, pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}},

        {42, pak::bytes{0x2A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}}
    }).with_info({
        .static_size = 8
    });

    pak::expect(pak::uint64.is_within_value_range(18446744073709551615u));
    pak::expect(pak::uint64.is_within_value_range(0));

    pak::expect(pak::uint64.endian() == std::endian::little);
}

[[=pak::test]]
constexpr auto test_uint64_big_endian() -> void {
    pak::test_data_type(pak::uint64.big_endian(), {
        {0,                     pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {1,                     pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01}},
        {127,                   pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7F}},
        {128,                   pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80}},
        {255,                   pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF}},
        {256,                   pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00}},
        {32767,                 pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7F, 0xFF}},
        {32768,                 pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x00}},
        {65535,                 pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF}},
        {65536,                 pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00}},
        {2147483647,            pak::bytes{0x00, 0x00, 0x00, 0x00, 0x7F, 0xFF, 0xFF, 0xFF}},
        {2147483648,            pak::bytes{0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00}},
        {4294967295,            pak::bytes{0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF}},
        {4294967296,            pak::bytes{0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00}},
        {9223372036854775807,   pak::bytes{0x7F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}},
        {9223372036854775808u,  pak::bytes{0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {18446744073709551615u, pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}},

        {42, pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x2A}}
    }).with_info({
        .static_size = 8
    });

    pak::expect(pak::uint64.big_endian().is_within_value_range(18446744073709551615u));
    pak::expect(pak::uint64.big_endian().is_within_value_range(0));

    pak::expect(pak::uint64.big_endian().endian() == std::endian::big);
}

[[=pak::test]]
constexpr auto test_int64() -> void {
    pak::test_data_type(pak::int64, {
        {0,                   pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {1,                   pak::bytes{0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {127,                 pak::bytes{0x7F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {128,                 pak::bytes{0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {255,                 pak::bytes{0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {256,                 pak::bytes{0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {32767,               pak::bytes{0xFF, 0x7F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {32768,               pak::bytes{0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {65535,               pak::bytes{0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {65536,               pak::bytes{0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {2147483647,          pak::bytes{0xFF, 0xFF, 0xFF, 0x7F, 0x00, 0x00, 0x00, 0x00}},
        {2147483648,          pak::bytes{0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00}},
        {4294967295,          pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00}},
        {4294967296,          pak::bytes{0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00}},
        {9223372036854775807, pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x7F}},

        {-1,                       pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}},
        {-127,                     pak::bytes{0x81, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}},
        {-128,                     pak::bytes{0x80, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}},
        {-255,                     pak::bytes{0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}},
        {-256,                     pak::bytes{0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}},
        {-32767,                   pak::bytes{0x01, 0x80, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}},
        {-32768,                   pak::bytes{0x00, 0x80, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}},
        {-65535,                   pak::bytes{0x01, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}},
        {-65536,                   pak::bytes{0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}},
        {-2147483647,              pak::bytes{0x01, 0x00, 0x00, 0x80, 0xFF, 0xFF, 0xFF, 0xFF}},
        {-2147483648,              pak::bytes{0x00, 0x00, 0x00, 0x80, 0xFF, 0xFF, 0xFF, 0xFF}},
        {-4294967295,              pak::bytes{0x01, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF}},
        {-4294967296,              pak::bytes{0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF}},
        {-9223372036854775807,     pak::bytes{0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80}},
        {-9223372036854775807 - 1, pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80}},

        {42,  pak::bytes{0x2A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {-42, pak::bytes{0xD6, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}}
    }).with_info({
        .static_size = 8
    });

    pak::expect(pak::int64.is_within_value_range(9223372036854775807));
    pak::expect(pak::int64.is_within_value_range(-9223372036854775807 - 1));

    pak::expect(pak::int64.endian() == std::endian::little);
}

[[=pak::test]]
constexpr auto test_int64_big_endian() -> void {
    pak::test_data_type(pak::int64.big_endian(), {
        {0,                   pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {1,                   pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01}},
        {127,                 pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7F}},
        {128,                 pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80}},
        {255,                 pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF}},
        {256,                 pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00}},
        {32767,               pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7F, 0xFF}},
        {32768,               pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x00}},
        {65535,               pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF}},
        {65536,               pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00}},
        {2147483647,          pak::bytes{0x00, 0x00, 0x00, 0x00, 0x7F, 0xFF, 0xFF, 0xFF}},
        {2147483648,          pak::bytes{0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00}},
        {4294967295,          pak::bytes{0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF}},
        {4294967296,          pak::bytes{0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00}},
        {9223372036854775807, pak::bytes{0x7F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}},

        {-1,                       pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}},
        {-127,                     pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x81}},
        {-128,                     pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x80}},
        {-255,                     pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x01}},
        {-256,                     pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00}},
        {-32767,                   pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x80, 0x01}},
        {-32768,                   pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x80, 0x00}},
        {-65535,                   pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x01}},
        {-65536,                   pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00}},
        {-2147483647,              pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0x80, 0x00, 0x00, 0x01}},
        {-2147483648,              pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0x80, 0x00, 0x00, 0x00}},
        {-4294967295,              pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x01}},
        {-4294967296,              pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00}},
        {-9223372036854775807,     pak::bytes{0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01}},
        {-9223372036854775807 - 1, pak::bytes{0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},

        {42,  pak::bytes{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x2A}},
        {-42, pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xD6}}
    }).with_info({
        .static_size = 8
    });

    pak::expect(pak::int64.big_endian().is_within_value_range(9223372036854775807));
    pak::expect(pak::int64.big_endian().is_within_value_range(-9223372036854775807 - 1));

    pak::expect(pak::int64.big_endian().endian() == std::endian::big);
}

constexpr inline auto uint24 = pak::types::integer<std::int_least32_t, {
    .endian    = std::endian::little,
    .bit_width = 24,
    .is_signed = false
}>{};

constexpr inline auto int24 = pak::types::integer<std::int_least32_t, {
    .endian    = std::endian::little,
    .bit_width = 24,
    .is_signed = true
}>{};

[[=pak::test]]
constexpr auto test_uint24() -> void {
    pak::test_data_type(uint24, {
        {0,        pak::bytes{0x00, 0x00, 0x00}},
        {1,        pak::bytes{0x01, 0x00, 0x00}},
        {127,      pak::bytes{0x7F, 0x00, 0x00}},
        {128,      pak::bytes{0x80, 0x00, 0x00}},
        {255,      pak::bytes{0xFF, 0x00, 0x00}},
        {256,      pak::bytes{0x00, 0x01, 0x00}},
        {32767,    pak::bytes{0xFF, 0x7F, 0x00}},
        {32768,    pak::bytes{0x00, 0x80, 0x00}},
        {65535,    pak::bytes{0xFF, 0xFF, 0x00}},
        {65536,    pak::bytes{0x00, 0x00, 0x01}},
        {8388607,  pak::bytes{0xFF, 0xFF, 0x7F}},
        {8388608,  pak::bytes{0x00, 0x00, 0x80}},
        {16777215, pak::bytes{0xFF, 0xFF, 0xFF}},

        {42, pak::bytes{0x2A, 0x00, 0x00}},
    }).with_info({
        .static_size = 3
    });

    pak::expect(uint24.is_within_value_range(16777215));
    pak::expect(uint24.is_within_value_range(0));

    pak::expect(not uint24.is_within_value_range(16777216));
    pak::expect(not uint24.is_within_value_range(-1));

    auto writer = pak::void_writer{};

    pak::expect_error(uint24.pack(writer, 16777216))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 24,
            .is_signed = false
        });

    pak::expect_error(uint24.pack(writer, -1))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 24,
            .is_signed = false
        });

    pak::expect(uint24.endian() == std::endian::little);
}

[[=pak::test]]
constexpr auto test_uint24_big_endian() -> void {
    pak::test_data_type(uint24.big_endian(), {
        {0,        pak::bytes{0x00, 0x00, 0x00}},
        {1,        pak::bytes{0x00, 0x00, 0x01}},
        {127,      pak::bytes{0x00, 0x00, 0x7F}},
        {128,      pak::bytes{0x00, 0x00, 0x80}},
        {255,      pak::bytes{0x00, 0x00, 0xFF}},
        {256,      pak::bytes{0x00, 0x01, 0x00}},
        {32767,    pak::bytes{0x00, 0x7F, 0xFF}},
        {32768,    pak::bytes{0x00, 0x80, 0x00}},
        {65535,    pak::bytes{0x00, 0xFF, 0xFF}},
        {65536,    pak::bytes{0x01, 0x00, 0x00}},
        {8388607,  pak::bytes{0x7F, 0xFF, 0xFF}},
        {8388608,  pak::bytes{0x80, 0x00, 0x00}},
        {16777215, pak::bytes{0xFF, 0xFF, 0xFF}},

        {42, pak::bytes{0x00, 0x00, 0x2A}},
    }).with_info({
        .static_size = 3
    });

    pak::expect(uint24.big_endian().is_within_value_range(16777215));
    pak::expect(uint24.big_endian().is_within_value_range(0));

    pak::expect(not uint24.big_endian().is_within_value_range(16777216));
    pak::expect(not uint24.big_endian().is_within_value_range(-1));

    auto writer = pak::void_writer{};

    pak::expect_error(uint24.big_endian().pack(writer, 16777216))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 24,
            .is_signed = false
        });

    pak::expect_error(uint24.big_endian().pack(writer, -1))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 24,
            .is_signed = false
        });

    pak::expect(uint24.big_endian().endian() == std::endian::big);
}

[[=pak::test]]
constexpr auto test_int24() -> void {
    pak::test_data_type(int24, {
        {0,       pak::bytes{0x00, 0x00, 0x00}},
        {1,       pak::bytes{0x01, 0x00, 0x00}},
        {127,     pak::bytes{0x7F, 0x00, 0x00}},
        {128,     pak::bytes{0x80, 0x00, 0x00}},
        {255,     pak::bytes{0xFF, 0x00, 0x00}},
        {256,     pak::bytes{0x00, 0x01, 0x00}},
        {32767,   pak::bytes{0xFF, 0x7F, 0x00}},
        {32768,   pak::bytes{0x00, 0x80, 0x00}},
        {65535,   pak::bytes{0xFF, 0xFF, 0x00}},
        {65536,   pak::bytes{0x00, 0x00, 0x01}},
        {8388607, pak::bytes{0xFF, 0xFF, 0x7F}},

        {-1,       pak::bytes{0xFF, 0xFF, 0xFF}},
        {-127,     pak::bytes{0x81, 0xFF, 0xFF}},
        {-128,     pak::bytes{0x80, 0xFF, 0xFF}},
        {-255,     pak::bytes{0x01, 0xFF, 0xFF}},
        {-256,     pak::bytes{0x00, 0xFF, 0xFF}},
        {-32767,   pak::bytes{0x01, 0x80, 0xFF}},
        {-32768,   pak::bytes{0x00, 0x80, 0xFF}},
        {-65535,   pak::bytes{0x01, 0x00, 0xFF}},
        {-65536,   pak::bytes{0x00, 0x00, 0xFF}},
        {-8388607, pak::bytes{0x01, 0x00, 0x80}},
        {-8388608, pak::bytes{0x00, 0x00, 0x80}},

        {42,  pak::bytes{0x2A, 0x00, 0x00}},
        {-42, pak::bytes{0xD6, 0xFF, 0xFF}}
    }).with_info({
        .static_size = 3
    });

    pak::expect(int24.is_within_value_range(8388607));
    pak::expect(int24.is_within_value_range(-8388608));

    pak::expect(not int24.is_within_value_range(8388608));
    pak::expect(not int24.is_within_value_range(-8388609));

    auto writer = pak::void_writer{};

    pak::expect_error(int24.pack(writer, 8388608))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 24,
            .is_signed = true
        });

    pak::expect_error(int24.pack(writer, -8388609))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 24,
            .is_signed = true
        });

    pak::expect(int24.endian() == std::endian::little);
}

[[=pak::test]]
constexpr auto test_int24_big_endian() -> void {
    pak::test_data_type(int24.big_endian(), {
        {0,       pak::bytes{0x00, 0x00, 0x00}},
        {1,       pak::bytes{0x00, 0x00, 0x01}},
        {127,     pak::bytes{0x00, 0x00, 0x7F}},
        {128,     pak::bytes{0x00, 0x00, 0x80}},
        {255,     pak::bytes{0x00, 0x00, 0xFF}},
        {256,     pak::bytes{0x00, 0x01, 0x00}},
        {32767,   pak::bytes{0x00, 0x7F, 0xFF}},
        {32768,   pak::bytes{0x00, 0x80, 0x00}},
        {65535,   pak::bytes{0x00, 0xFF, 0xFF}},
        {65536,   pak::bytes{0x01, 0x00, 0x00}},
        {8388607, pak::bytes{0x7F, 0xFF, 0xFF}},

        {-1,       pak::bytes{0xFF, 0xFF, 0xFF}},
        {-127,     pak::bytes{0xFF, 0xFF, 0x81}},
        {-128,     pak::bytes{0xFF, 0xFF, 0x80}},
        {-255,     pak::bytes{0xFF, 0xFF, 0x01}},
        {-256,     pak::bytes{0xFF, 0xFF, 0x00}},
        {-32767,   pak::bytes{0xFF, 0x80, 0x01}},
        {-32768,   pak::bytes{0xFF, 0x80, 0x00}},
        {-65535,   pak::bytes{0xFF, 0x00, 0x01}},
        {-65536,   pak::bytes{0xFF, 0x00, 0x00}},
        {-8388607, pak::bytes{0x80, 0x00, 0x01}},
        {-8388608, pak::bytes{0x80, 0x00, 0x00}},

        {42,  pak::bytes{0x00, 0x00, 0x2A}},
        {-42, pak::bytes{0xFF, 0xFF, 0xD6}}
    }).with_info({
        .static_size = 3
    });

    pak::expect(int24.big_endian().is_within_value_range(8388607));
    pak::expect(int24.big_endian().is_within_value_range(-8388608));

    pak::expect(not int24.big_endian().is_within_value_range(8388608));
    pak::expect(not int24.big_endian().is_within_value_range(-8388609));

    auto writer = pak::void_writer{};

    pak::expect_error(int24.big_endian().pack(writer, 8388608))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 24,
            .is_signed = true
        });

    pak::expect_error(int24.big_endian().pack(writer, -8388609))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 24,
            .is_signed = true
        });

    pak::expect(int24.big_endian().endian() == std::endian::big);
}

int main() {
    pak::test_all();
}
