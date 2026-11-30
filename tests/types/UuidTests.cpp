#include <catch2/catch_test_macros.hpp>
#include <mach/uuid.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <compare>
#include <cstdint>
#include <functional>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <thread>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

TEST_CASE("UUID default construction and special values", "[uuid]") {
    SECTION("Default-constructed UUID is nil") {
        const mach::uuid id;

        REQUIRE(id.isNil());
        REQUIRE_FALSE(id.isMax());
        REQUIRE(id == mach::uuid::nil());
    }

    SECTION("Nil UUID contains only zero bytes") {
        constexpr auto id = mach::uuid::nil();

        REQUIRE(id.isNil());
        REQUIRE_FALSE(id.isMax());
        REQUIRE(id.toString() == "00000000-0000-0000-0000-000000000000");

        REQUIRE(std::ranges::all_of(id.bytes(), [](auto byte) {
            return byte == 0x00;
        }));
    }

    SECTION("Max UUID contains only maximum byte values") {
        constexpr auto id = mach::uuid::max();

        REQUIRE(id.isMax());
        REQUIRE_FALSE(id.isNil());
        REQUIRE(id.toString() == "ffffffff-ffff-ffff-ffff-ffffffffffff");

        REQUIRE(std::ranges::all_of(id.bytes(), [](auto byte) {
            return byte == 0xFF;
        }));
    }
}

TEST_CASE("UUID can be constructed from raw bytes", "[uuid]") {
    constexpr std::array<std::uint8_t, 16> bytes{
        0x55,
        0x0E,
        0x84,
        0x00,
        0xE2,
        0x9B,
        0x41,
        0xD4,
        0xA7,
        0x16,
        0x44,
        0x66,
        0x55,
        0x44,
        0x00,
        0x00};

    constexpr mach::uuid id{bytes};

    REQUIRE(id.bytes() == bytes);
    REQUIRE_FALSE(id.isNil());
    REQUIRE_FALSE(id.isMax());
    REQUIRE(id.toString() == "550e8400-e29b-41d4-a716-446655440000");
}

TEST_CASE("UUID parses supported string representations", "[uuid]") {
    constexpr std::array<std::string_view, 6> inputs{
        "550e8400-e29b-41d4-a716-446655440000",
        "550E8400-E29B-41D4-A716-446655440000",
        "550e8400e29b41d4a716446655440000",
        "550E8400E29B41D4A716446655440000",
        "{550e8400-e29b-41d4-a716-446655440000}",
        "{550e8400e29b41d4a716446655440000}"};

    for (const auto input : inputs) {
        CAPTURE(input);

        const auto id = mach::uuid::parse(input);

        REQUIRE(id.toString() == "550e8400-e29b-41d4-a716-446655440000");

        const auto result = mach::uuid::tryParse(input);

        REQUIRE(result.has_value());
        REQUIRE(*result == id);
    }
}

TEST_CASE("UUID parses special values", "[uuid]") {
    constexpr std::string_view nil = "00000000-0000-0000-0000-000000000000";

    constexpr std::string_view max = "ffffffff-ffff-ffff-ffff-ffffffffffff";

    REQUIRE(mach::uuid::parse(nil) == mach::uuid::nil());
    REQUIRE(mach::uuid::parse(max) == mach::uuid::max());

    REQUIRE(mach::uuid::tryParse(nil) == mach::uuid::nil());
    REQUIRE(mach::uuid::tryParse(max) == mach::uuid::max());
}

TEST_CASE("UUID rejects malformed string representations", "[uuid]") {
    SECTION("UUID rejects malformed string representations") {
        constexpr std::array<std::string_view, 14> inputs{
            "",
            " ",
            "invalid",
            "550e8400-e29b-41d4-a716-44665544000",
            "550e8400-e29b-41d4-a716-4466554400000",
            "550e8400-e29b-41d4-a716-44665544000g",
            "550e8400-e29b-41d4-a716-44665544000-",
            "550e8400e-29b-41d4-a716-446655440000",
            "{550e8400-e29b-41d4-a716-446655440000",
            "550e8400-e29b-41d4-a716-446655440000}",
            " 550e8400-e29b-41d4-a716-446655440000",
            "550e8400-e29b-41d4-a716-446655440000 ",
            "550e8400-e29b-41d4-a716-446655440000x",
            "550e8400e29b41d4a71644665544000"};

        for (const auto input : inputs) {
            CAPTURE(input);

            REQUIRE_THROWS_AS(mach::uuid::parse(input), std::runtime_error);

            REQUIRE_FALSE(mach::uuid::tryParse(input).has_value());
        }
    }

    SECTION("UUID rejects embedded null characters") {
        constexpr std::string_view input{"550e8400-e29b-41d4-a716-44665544000\0", 36};

        REQUIRE_THROWS_AS(mach::uuid::parse(input), std::runtime_error);

        REQUIRE_FALSE(mach::uuid::tryParse(input).has_value());
    }

    SECTION("UUID rejects null characters after valid representations") {
        constexpr std::string_view input{"550e8400-e29b-41d4-a716-446655440000\0", 37};

        REQUIRE_THROWS_AS(mach::uuid::parse(input), std::runtime_error);

        REQUIRE_FALSE(mach::uuid::tryParse(input).has_value());
    }
}

TEST_CASE("UUID detects standardized versions", "[uuid]") {
    using mach::UuidVersion;

    const std::array<std::pair<std::string_view, UuidVersion>, 8> cases{
        {{"550e8400-e29b-11d4-a716-446655440000", UuidVersion::V1},
         {"550e8400-e29b-21d4-a716-446655440000", UuidVersion::V2},
         {"550e8400-e29b-31d4-a716-446655440000", UuidVersion::V3},
         {"550e8400-e29b-41d4-a716-446655440000", UuidVersion::V4},
         {"550e8400-e29b-51d4-a716-446655440000", UuidVersion::V5},
         {"550e8400-e29b-61d4-a716-446655440000", UuidVersion::V6},
         {"550e8400-e29b-71d4-a716-446655440000", UuidVersion::V7},
         {"550e8400-e29b-81d4-a716-446655440000", UuidVersion::V8}}};

    for (const auto& [input, expected] : cases) {
        CAPTURE(input);

        REQUIRE(mach::uuid::parse(input).version() == expected);
    }
}

TEST_CASE("UUID detects unknown versions", "[uuid]") {
    SECTION("UUID detects unknown versions") {
        constexpr std::array<std::string_view, 8> inputs{
            "550e8400-e29b-01d4-a716-446655440000",
            "550e8400-e29b-91d4-a716-446655440000",
            "550e8400-e29b-a1d4-a716-446655440000",
            "550e8400-e29b-b1d4-a716-446655440000",
            "550e8400-e29b-c1d4-a716-446655440000",
            "550e8400-e29b-d1d4-a716-446655440000",
            "550e8400-e29b-e1d4-a716-446655440000",
            "550e8400-e29b-f1d4-a716-446655440000"};

        for (const auto input : inputs) {
            CAPTURE(input);

            REQUIRE(mach::uuid::parse(input).version() == mach::UuidVersion::Unknown);
        }
    }

    SECTION("Special UUID values have unknown versions") {
        REQUIRE(mach::uuid::nil().version() == mach::UuidVersion::Unknown);

        REQUIRE(mach::uuid::max().version() == mach::UuidVersion::Unknown);
    }
}

TEST_CASE("UUID detects all variants", "[uuid]") {
    SECTION("UUID detects all variants") {
        using mach::UuidVariant;

        constexpr std::array<std::pair<std::uint8_t, UuidVariant>, 8> cases{
            {{0x00, UuidVariant::Ncs},
             {0x7F, UuidVariant::Ncs},
             {0x80, UuidVariant::Rfc9562},
             {0xBF, UuidVariant::Rfc9562},
             {0xC0, UuidVariant::Microsoft},
             {0xDF, UuidVariant::Microsoft},
             {0xE0, UuidVariant::Reserved},
             {0xFF, UuidVariant::Reserved}}};

        for (const auto& [byte, expected] : cases) {
            CAPTURE(byte);

            std::array<std::uint8_t, 16> bytes{};
            bytes[8] = byte;

            REQUIRE(mach::uuid{bytes}.variant() == expected);
        }
    }

    SECTION("Special UUID values have expected variants") {
        REQUIRE(mach::uuid::nil().variant() == mach::UuidVariant::Ncs);

        REQUIRE(mach::uuid::max().variant() == mach::UuidVariant::Reserved);
    }
}

TEST_CASE("UUID version detection respects variant", "[uuid]") {
    constexpr std::array<std::uint8_t, 6> variants{0x00, 0x7F, 0xC0, 0xDF, 0xE0, 0xFF};

    for (const auto variant : variants) {
        CAPTURE(variant);

        std::array<std::uint8_t, 16> bytes{};
        bytes[6] = 0x40;
        bytes[8] = variant;

        REQUIRE(mach::uuid{bytes}.version() == mach::UuidVersion::Unknown);
    }
}

TEST_CASE("UUID v4 generation produces valid random UUIDs", "[uuid]") {
    for (int i = 0; i < 100; ++i) {
        const auto id = mach::uuid::v4();

        REQUIRE(id.version() == mach::UuidVersion::V4);
        REQUIRE(id.variant() == mach::UuidVariant::Rfc9562);
        REQUIRE_FALSE(id.isNil());
        REQUIRE_FALSE(id.isMax());
        REQUIRE(mach::uuid::parse(id.toString()) == id);
    }
}

TEST_CASE("UUID v7 generation produces valid time-based UUIDs", "[uuid]") {
    for (int i = 0; i < 100; ++i) {
        const auto id = mach::uuid::v7();

        REQUIRE(id.version() == mach::UuidVersion::V7);
        REQUIRE(id.variant() == mach::UuidVariant::Rfc9562);
        REQUIRE_FALSE(id.isNil());
        REQUIRE_FALSE(id.isMax());
        REQUIRE(mach::uuid::parse(id.toString()) == id);
    }
}

TEST_CASE("UUID v4 generation produces unique values", "[uuid]") {
    constexpr std::size_t count = 10'000;

    std::unordered_set<mach::uuid> ids;
    ids.reserve(count);

    for (std::size_t i = 0; i < count; ++i) {
        ids.insert(mach::uuid::v4());
    }

    REQUIRE(ids.size() == count);
}

TEST_CASE("UUID v7 generation produces unique values", "[uuid]") {
    constexpr std::size_t count = 10'000;

    std::unordered_set<mach::uuid> ids;
    ids.reserve(count);

    for (std::size_t i = 0; i < count; ++i) {
        ids.insert(mach::uuid::v7());
    }

    REQUIRE(ids.size() == count);
}

TEST_CASE("UUID v7 encodes the current Unix timestamp", "[uuid]") {
    using namespace std::chrono;

    const auto before = duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();

    const auto id = mach::uuid::v7();

    const auto after = duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();

    std::uint64_t timestamp = 0;

    for (std::size_t i = 0; i < 6; ++i) {
        timestamp = (timestamp << 8) | id.bytes()[i];
    }

    REQUIRE(timestamp >= static_cast<std::uint64_t>(before));
    REQUIRE(timestamp <= static_cast<std::uint64_t>(after));
}

TEST_CASE("UUID generation supports concurrent threads", "[uuid]") {
    constexpr std::size_t threadCount = 8;
    constexpr std::size_t countPerThread = 1'000;
    constexpr std::size_t totalCount = threadCount * countPerThread;

    const auto testGenerator = [](auto generator) {
        std::vector<mach::uuid> ids(totalCount);
        std::vector<std::jthread> threads;
        threads.reserve(threadCount);

        for (std::size_t t = 0; t < threadCount; ++t) {
            threads.emplace_back([&, t] {
                const auto offset = t * countPerThread;

                for (std::size_t i = 0; i < countPerThread; ++i) {
                    ids[offset + i] = generator();
                }
            });
        }

        for (auto& thread : threads) {
            thread.join();
        }

        const std::unordered_set<mach::uuid> unique(ids.begin(), ids.end());

        REQUIRE(unique.size() == totalCount);
    };

    SECTION("Version 4") {
        testGenerator(&mach::uuid::v4);
    }

    SECTION("Version 7") {
        testGenerator(&mach::uuid::v7);
    }
}

TEST_CASE("UUID supports equality comparisons", "[uuid]") {
    const auto a = mach::uuid::parse("550e8400-e29b-41d4-a716-446655440000");

    const auto b = mach::uuid::parse("550E8400E29B41D4A716446655440000");

    const auto c = mach::uuid::parse("550e8400-e29b-41d4-a716-446655440001");

    REQUIRE(a == b);
    REQUIRE_FALSE(a != b);
    REQUIRE(a != c);
    REQUIRE_FALSE(a == c);
}

TEST_CASE("UUID supports lexicographical ordering", "[uuid]") {
    SECTION("UUID supports lexicographical ordering") {
        const auto a = mach::uuid::parse("550e8400-e29b-41d4-a716-446655440000");

        const auto b = mach::uuid::parse("550e8400-e29b-41d4-a716-446655440001");

        REQUIRE(a < b);
        REQUIRE(b > a);
        REQUIRE(a <= b);
        REQUIRE(b >= a);
        REQUIRE(a <= a);
        REQUIRE(a >= a);
        REQUIRE((a <=> a) == std::strong_ordering::equal);
        REQUIRE((a <=> b) == std::strong_ordering::less);
        REQUIRE((b <=> a) == std::strong_ordering::greater);
    }

    SECTION("Nil and max UUIDs establish ordering boundaries") {
        const auto id = mach::uuid::parse("550e8400-e29b-41d4-a716-446655440000");

        REQUIRE(mach::uuid::nil() < id);
        REQUIRE(id < mach::uuid::max());
        REQUIRE(mach::uuid::nil() < mach::uuid::max());
    }

    SECTION("UUID ordering prioritizes earlier bytes") {
        const auto a = mach::uuid::parse("00ffffff-ffff-ffff-ffff-ffffffffffff");

        const auto b = mach::uuid::parse("01000000-0000-0000-0000-000000000000");

        REQUIRE(a < b);
        REQUIRE(b > a);
    }
}

TEST_CASE("Equal UUIDs produce equal hashes", "[uuid]") {
    const auto a = mach::uuid::parse("550e8400-e29b-41d4-a716-446655440000");

    const auto b = mach::uuid::parse("550E8400E29B41D4A716446655440000");

    REQUIRE(a.hash() == b.hash());
    REQUIRE(a.hash() == a.hash());
    REQUIRE(std::hash<mach::uuid>{}(a) == a.hash());
    REQUIRE(std::hash<mach::uuid>{}(a) == std::hash<mach::uuid>{}(b));
}

TEST_CASE("UUID supports unordered containers", "[uuid]") {
    SECTION("UUID supports unordered sets") {
        const auto a = mach::uuid::v4();
        const auto b = mach::uuid::v7();
        const auto copy = mach::uuid::parse(a.toString());

        std::unordered_set<mach::uuid> ids;

        REQUIRE(ids.insert(a).second);
        REQUIRE(ids.insert(b).second);
        REQUIRE_FALSE(ids.insert(copy).second);

        REQUIRE(ids.size() == 2);
        REQUIRE(ids.contains(a));
        REQUIRE(ids.contains(b));
        REQUIRE(ids.contains(copy));
        REQUIRE_FALSE(ids.contains(mach::uuid::nil()));
    }

    SECTION("UUID supports unordered maps") {
        const auto a = mach::uuid::v4();
        const auto b = mach::uuid::v7();
        const auto copy = mach::uuid::parse(a.toString());

        std::unordered_map<mach::uuid, int> values;

        values.emplace(a, 10);
        values.emplace(b, 20);

        REQUIRE(values.size() == 2);
        REQUIRE(values.at(a) == 10);
        REQUIRE(values.at(b) == 20);
        REQUIRE(values.at(copy) == 10);

        values[copy] = 30;

        REQUIRE(values.at(a) == 30);
        REQUIRE(values.size() == 2);
    }
}

TEST_CASE("UUID supports stream output", "[uuid]") {
    SECTION("UUID supports stream output") {
        const auto id = mach::uuid::parse("550E8400E29B41D4A716446655440000");

        std::ostringstream stream;
        stream << id;

        REQUIRE(stream.str() == "550e8400-e29b-41d4-a716-446655440000");
    }

    SECTION("Special UUID values support stream output") {
        std::ostringstream stream;

        stream << mach::uuid::nil() << ' ' << mach::uuid::max();

        REQUIRE(
            stream.str() == "00000000-0000-0000-0000-000000000000 "
                            "ffffffff-ffff-ffff-ffff-ffffffffffff");
    }

    SECTION("UUID supports stream chaining") {
        const auto id = mach::uuid::v4();

        std::ostringstream stream;

        auto& result = (stream << "UUID: " << id << '!');

        REQUIRE(&result == &stream);
        REQUIRE(stream.str() == "UUID: " + id.toString() + "!");
    }
}

TEST_CASE("UUID supports JSON string serialization", "[uuid]") {
    SECTION("UUID serializes to a JSON string") {
        const auto id = mach::uuid::parse("550E8400E29B41D4A716446655440000");

        const nlohmann::json json = id;

        REQUIRE(json.is_string());
        REQUIRE(json == "550e8400-e29b-41d4-a716-446655440000");
    }

    SECTION("UUID deserializes from a JSON string") {
        const nlohmann::json json = "550E8400E29B41D4A716446655440000";

        const auto id = json.get<mach::uuid>();

        REQUIRE(id.toString() == "550e8400-e29b-41d4-a716-446655440000");
    }

    SECTION("UUID supports JSON round-trip serialization") {
        const std::array ids{
            mach::uuid::nil(),
            mach::uuid::max(),
            mach::uuid::v4(),
            mach::uuid::v7()};

        for (const auto& id : ids) {
            const nlohmann::json json = id;

            REQUIRE(json.get<mach::uuid>() == id);
        }
    }
}

TEST_CASE("UUID rejects invalid JSON values", "[uuid]") {
    SECTION("UUID rejects malformed JSON strings") {
        const nlohmann::json json = "invalid-uuid";

        REQUIRE_THROWS_AS(json.get<mach::uuid>(), std::runtime_error);
    }

    SECTION("UUID rejects incompatible JSON types") {
        const std::array<nlohmann::json, 6>
            inputs{nullptr, true, 42, 3.14, nlohmann::json::array(), nlohmann::json::object()};

        for (const auto& input : inputs) {
            CAPTURE(input);

            REQUIRE_THROWS_AS(input.get<mach::uuid>(), nlohmann::json::type_error);
        }
    }
}

TEST_CASE("UUID supports JSON collections and get_to", "[uuid]") {
    SECTION("UUID supports JSON collection serialization") {
        const std::vector<mach::uuid> ids{mach::uuid::nil(), mach::uuid::v4(), mach::uuid::v7()};

        const nlohmann::json json = ids;

        REQUIRE(json.is_array());
        REQUIRE(json.size() == ids.size());
        REQUIRE(json.get<std::vector<mach::uuid>>() == ids);
    }

    SECTION("UUID supports JSON get_to") {
        const auto expected = mach::uuid::v4();
        const nlohmann::json json = expected;

        mach::uuid id;

        json.get_to(id);

        REQUIRE(id == expected);
    }
}

TEST_CASE("UUID validates textual representations", "[uuid]") {
    SECTION("Valid representations") {
        constexpr std::array<std::string_view, 10> inputs{
            "550e8400-e29b-41d4-a716-446655440000",
            "550E8400-E29B-41D4-A716-446655440000",
            "550e8400-E29B-41d4-A716-446655440000",
            "550e8400e29b41d4a716446655440000",
            "550E8400E29B41D4A716446655440000",
            "{550e8400-e29b-41d4-a716-446655440000}",
            "{550e8400e29b41d4a716446655440000}",
            "00000000-0000-0000-0000-000000000000",
            "ffffffff-ffff-ffff-ffff-ffffffffffff",
            "550e8400-e29b-f1d4-a716-446655440000"};

        for (const auto input : inputs) {
            CAPTURE(input);
            REQUIRE(mach::uuid::isValid(input));
        }
    }

    SECTION("Invalid representations") {
        constexpr std::array<std::string_view, 16> inputs{
            "",
            " ",
            "invalid",
            "g50e8400-e29b-41d4-a716-446655440000",
            "550e8400-e29b-41d4-a716-44665544000g",
            "550e8400-e29b-41d4-a716-44665544000",
            "550e8400-e29b-41d4-a716-4466554400000",
            "550e8400_e29b-41d4-a716-446655440000",
            "550e8400e29b41d4a71644665544000",
            "{550e8400-e29b-41d4-a716-446655440000",
            "550e8400-e29b-41d4-a716-446655440000}",
            " 550e8400-e29b-41d4-a716-446655440000",
            "550e8400-e29b-41d4-a716-446655440000 ",
            "550e8400-e29b-41d4-a716-446655440000x",
            "{}",
            "{550e8400e29b41d4a71644665544000g}"};

        for (const auto input : inputs) {
            CAPTURE(input);
            REQUIRE_FALSE(mach::uuid::isValid(input));
        }
    }
}

namespace
{
    static_assert(sizeof(mach::uuid) == 16);

    static_assert(std::is_trivially_copyable_v<mach::uuid>);
    static_assert(std::is_standard_layout_v<mach::uuid>);

    static_assert(std::is_nothrow_default_constructible_v<mach::uuid>);
    static_assert(std::is_nothrow_copy_constructible_v<mach::uuid>);
    static_assert(std::is_nothrow_move_constructible_v<mach::uuid>);
    static_assert(std::is_nothrow_copy_assignable_v<mach::uuid>);
    static_assert(std::is_nothrow_move_assignable_v<mach::uuid>);
    static_assert(std::is_nothrow_destructible_v<mach::uuid>);

    static_assert(mach::uuid{}.isNil());

    static_assert(mach::uuid::nil().isNil());
    static_assert(mach::uuid::max().isMax());

    static_assert(!mach::uuid::nil().isMax());
    static_assert(!mach::uuid::max().isNil());

    static_assert(mach::uuid::nil() == mach::uuid{});
    static_assert(mach::uuid::nil() < mach::uuid::max());

    static_assert(mach::uuid::nil().version() == mach::UuidVersion::Unknown);

    static_assert(mach::uuid::nil().variant() == mach::UuidVariant::Ncs);

    static_assert(mach::uuid::max().variant() == mach::UuidVariant::Reserved);

    static_assert(mach::uuid::nil().bytes()[0] == 0x00);
    static_assert(mach::uuid::max().bytes()[0] == 0xFF);

    static_assert(noexcept(mach::uuid::tryParse("")));
    static_assert(noexcept(mach::uuid{}.hash()));
    static_assert(noexcept(std::hash<mach::uuid>{}(mach::uuid{})));

    static_assert(noexcept(mach::uuid{}.bytes()));
    static_assert(noexcept(mach::uuid{}.version()));
    static_assert(noexcept(mach::uuid{}.variant()));
    static_assert(noexcept(mach::uuid{}.isNil()));
    static_assert(noexcept(mach::uuid{}.isMax()));
    static_assert(noexcept(mach::uuid::isValid(std::string_view{})));
}
