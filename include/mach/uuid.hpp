#pragma once

#include <array>
#include <compare>
#include <cstdint>
#include <cstddef>
#include <functional>
#include <iosfwd>
#include <optional>
#include <string>
#include <string_view>

#include <nlohmann/json_fwd.hpp>

namespace mach
{
    enum class UuidVersion : std::uint8_t;
    enum class UuidVariant : std::uint8_t;

    class uuid {

    public:
        constexpr uuid() noexcept = default;
        constexpr explicit uuid(std::array<std::uint8_t, 16> value) noexcept;

        [[nodiscard]] static uuid v4();
        [[nodiscard]] static uuid v7();

        [[nodiscard]] static constexpr uuid nil() noexcept;
        [[nodiscard]] static constexpr uuid max() noexcept;

        [[nodiscard]] constexpr bool isNil() const noexcept;
        [[nodiscard]] constexpr bool isMax() const noexcept;

        [[nodiscard]] constexpr UuidVersion version() const noexcept;
        [[nodiscard]] constexpr UuidVariant variant() const noexcept;

        [[nodiscard]] static uuid parse(std::string_view value);
        [[nodiscard]] static std::optional<uuid> tryParse(std::string_view value) noexcept;

        [[nodiscard]] constexpr const std::array<std::uint8_t, 16>& bytes() const noexcept;
        std::string toString() const;

        constexpr bool operator==(const uuid& other) const noexcept = default;
        constexpr std::strong_ordering operator<=>(const uuid& other) const noexcept = default;

        [[nodiscard]] std::size_t hash() const noexcept;

    private:

        std::array<std::uint8_t, 16> m_value{};
    };

    enum class UuidVersion : std::uint8_t
    {
        Unknown = 0,
        V1 = 1,
        V2 = 2,
        V3 = 3,
        V4 = 4,
        V5 = 5,
        V6 = 6,
        V7 = 7,
        V8 = 8
    };

    enum class UuidVariant : std::uint8_t
    {
        Ncs,
        Rfc9562,
        Microsoft,
        Reserved
    };

    std::ostream& operator<<(std::ostream& os, const uuid& value);

    void to_json(nlohmann::json& j, const uuid& value);
    void from_json(const nlohmann::json& j, uuid& value);

    constexpr uuid::uuid(
        std::array<std::uint8_t, 16> value) noexcept
        : m_value(value)
    {}

    constexpr uuid uuid::nil() noexcept
    {
        return uuid{};
    }

    constexpr uuid uuid::max() noexcept
    {
        std::array<std::uint8_t, 16> value{};
        value.fill(0xFF);

        return uuid{ value };
    }

    constexpr bool uuid::isNil() const noexcept
    {
        constexpr auto minimum = nil();
        return m_value == minimum.m_value;
    }

    constexpr bool uuid::isMax() const noexcept
    {
        constexpr auto maximum = max();
        return m_value == maximum.m_value;
    }

    constexpr UuidVersion uuid::version() const noexcept
    {
        if (variant() != UuidVariant::Rfc9562)
            return UuidVersion::Unknown;

        const auto version = m_value[6] >> 4;

        if (version >= 1 && version <= 8)
            return static_cast<UuidVersion>(version);

        return UuidVersion::Unknown;
    }

    constexpr UuidVariant uuid::variant() const noexcept
    {
        const auto byte = m_value[8];

        if ((byte & 0x80) == 0x00)
            return UuidVariant::Ncs;

        if ((byte & 0xC0) == 0x80)
            return UuidVariant::Rfc9562;

        if ((byte & 0xE0) == 0xC0)
            return UuidVariant::Microsoft;

        return UuidVariant::Reserved;
    }

    constexpr const std::array<std::uint8_t, 16>& uuid::bytes() const noexcept {
		return m_value;
    }
}

namespace std
{
    template<>
    struct hash<mach::uuid>
    {
        std::size_t operator()(const mach::uuid& value) const noexcept
        {
            return value.hash();
        }
    };
}