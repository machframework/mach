#pragma once

#include <array>
#include <compare>
#include <cstddef>
#include <cstdint>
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

    /**
     * Represents a 128-bit universally unique identifier (UUID).
     *
     * Provides UUID generation, parsing, formatting, comparison,
     * hashing, and JSON interoperability.
     *
     * Supports generation of version 4 and version 7 UUIDs.
     */
    class uuid {

    public:
        /**
         * Constructs a nil UUID.
         */
        constexpr uuid() noexcept = default;

        /**
         * Constructs a UUID from its raw bytes without validation.
         *
         * @param value The 16 bytes of the UUID in network byte order.
         */
        constexpr explicit uuid(std::array<std::uint8_t, 16> value) noexcept;

        /**
         * Generates a random version 4 UUID.
         *
         * @return The generated UUID.
         *
         * @thread_safety This function is thread-safe.
         */
        [[nodiscard]] static uuid v4();

        /**
         * Generates a time-based version 7 UUID.
         * Strict monotonic ordering is not guaranteed.
         *
         * @return The generated UUID.
         *
         * @thread_safety This function is thread-safe.
         */
        [[nodiscard]] static uuid v7();

        /**
         * Returns the nil UUID.
         *
         * @return A UUID with all bits set to zero.
         *
         * @thread_safety This function is thread-safe.
         */
        [[nodiscard]] static constexpr uuid nil() noexcept;

        /**
         * Returns the max UUID.
         *
         * @return A UUID with all bits set to one.
         *
         * @thread_safety This function is thread-safe.
         */
        [[nodiscard]] static constexpr uuid max() noexcept;

        /**
         * Checks whether this UUID is the nil UUID.
         *
         * @return True if the UUID is nil, false otherwise.
         *
         * @thread_safety This function is thread-safe.
         */
        [[nodiscard]] constexpr bool isNil() const noexcept;

        /**
         * Checks whether this UUID is the max UUID.
         *
         * @return True if the UUID is max, false otherwise.
         *
         * @thread_safety This function is thread-safe.
         */
        [[nodiscard]] constexpr bool isMax() const noexcept;

        /**
         * Returns the version of this UUID.
         *
         * @return The UUID version, or UuidVersion::Unknown if the
         * version is unrecognized or the variant is not RFC 9562.
         *
         * @thread_safety This function is thread-safe.
         */
        [[nodiscard]] constexpr UuidVersion version() const noexcept;

        /**
         * Returns the variant of this UUID.
         *
         * @return The UUID variant.
         *
         * @thread_safety This function is thread-safe.
         */
        [[nodiscard]] constexpr UuidVariant variant() const noexcept;

        /**
         * Checks whether the given string represents a valid UUID.
         *
         * Accepts uppercase and lowercase hexadecimal characters,
         * with or without hyphens and enclosing braces.
         * Validation is independent of the UUID version and variant.
         *
         * @param value The string to validate.
         *
         * @return true if the string represents a valid UUID;
         *         otherwise, false.
         *
         * @thread_safety This function is thread-safe.
         */
        [[nodiscard]] static bool isValid(std::string_view value) noexcept;

        /**
         * Parses a UUID from its string representation.
         * Accepts case-insensitive hexadecimal digits, with or without
         * hyphens and optional surrounding braces.
         *
         * @param value The UUID string to parse.
         *
         * @return The parsed UUID.
         *
         * @throws std::runtime_error If the string representation is invalid.
         *
         * @thread_safety This function is thread-safe.
         */
        [[nodiscard]] static uuid parse(std::string_view value);

        /**
         * Attempts to parse a UUID from its string representation.
         * Accepts the same string representations as parse().
         *
         * @param value The UUID string to parse.
         *
         * @return The parsed UUID if successful, or std::nullopt otherwise.
         *
         * @thread_safety This function is thread-safe.
         */
        [[nodiscard]] static std::optional<uuid> tryParse(std::string_view value) noexcept;

        /**
         * Returns the raw bytes of this UUID.
         *
         * @return A constant reference to the 16 bytes of the UUID
         * in network byte order.
         *
         * @thread_safety This function is thread-safe.
         */
        [[nodiscard]] constexpr const std::array<std::uint8_t, 16>& bytes() const noexcept;

        /**
         * Returns the canonical string representation of this UUID
         * using lowercase hexadecimal digits in the 8-4-4-4-12 format.
         *
         * @return The 36-character UUID string.
         *
         * @thread_safety This function is thread-safe.
         */
        std::string toString() const;

        /**
         * Compares this UUID with another UUID for equality.
         *
         * @param other The UUID to compare with.
         *
         * @return True if the UUIDs contain identical bytes, false otherwise.
         *
         * @thread_safety This function is thread-safe.
         */
        constexpr bool operator==(const uuid& other) const noexcept = default;

        /**
         * Compares this UUID with another UUID lexicographically.
         *
         * @param other The UUID to compare with.
         *
         * @return The strong ordering relationship between the UUIDs.
         *
         * @thread_safety This function is thread-safe.
         */
        constexpr std::strong_ordering operator<=>(const uuid& other) const noexcept = default;

        /**
         * Computes a hash value for this UUID.
         * Hash values are not guaranteed to remain stable across
         * platforms or framework versions.
         *
         * @return The computed hash value.
         *
         * @thread_safety This function is thread-safe.
         */
        [[nodiscard]] std::size_t hash() const noexcept;

    private:
        std::array<std::uint8_t, 16> m_value{};
    };

    /**
     * Represents the version of a UUID.
     */
    enum class UuidVersion : std::uint8_t {
        Unknown = 0, ///< Unknown or unrecognized version.
        V1 = 1,      ///< Gregorian time-based UUID.
        V2 = 2,      ///< DCE Security UUID.
        V3 = 3,      ///< Name-based UUID using MD5.
        V4 = 4,      ///< Random UUID.
        V5 = 5,      ///< Name-based UUID using SHA-1.
        V6 = 6,      ///< Reordered Gregorian time-based UUID.
        V7 = 7,      ///< Unix time-based UUID.
        V8 = 8       ///< Custom UUID.
    };

    /**
     * Represents the variant of a UUID.
     */
    enum class UuidVariant : std::uint8_t {
        Ncs,       ///< Reserved for NCS backward compatibility.
        Rfc9562,   ///< RFC 9562 variant.
        Microsoft, ///< Reserved for Microsoft backward compatibility.
        Reserved   ///< Reserved for future definition.
    };

    /**
     * Writes the canonical string representation of a UUID to an output stream.
     *
     * @param os The output stream.
     * @param value The UUID to write.
     *
     * @return A reference to the output stream.
     *
     * @thread_safety This function is not thread-safe when the output
     * stream is shared without external synchronization.
     */
    std::ostream& operator<<(std::ostream& os, const uuid& value);

    /**
     * Serializes a UUID to a JSON string using its canonical representation.
     *
     * @param j The destination JSON value.
     * @param value The UUID to serialize.
     *
     * @thread_safety This function is not thread-safe when the destination
     * JSON value is accessed concurrently without external synchronization.
     */
    void to_json(nlohmann::json& j, const uuid& value);

    /**
     * Deserializes a UUID from a JSON string.
     * Accepts the same string representations as uuid::parse().
     *
     * @param j The source JSON value.
     * @param value The destination UUID.
     *
     * @throws nlohmann::json::type_error If the JSON value is not a string.
     * @throws std::runtime_error If the string representation is invalid.
     *
     * @thread_safety This function is not thread-safe when the destination
     * UUID is accessed concurrently without external synchronization.
     */
    void from_json(const nlohmann::json& j, uuid& value);

    constexpr uuid::uuid(std::array<std::uint8_t, 16> value) noexcept : m_value(value) {}

    constexpr uuid uuid::nil() noexcept {
        return uuid{};
    }

    constexpr uuid uuid::max() noexcept {
        std::array<std::uint8_t, 16> value{};
        value.fill(0xFF);

        return uuid{value};
    }

    constexpr bool uuid::isNil() const noexcept {
        constexpr auto minimum = nil();
        return m_value == minimum.m_value;
    }

    constexpr bool uuid::isMax() const noexcept {
        constexpr auto maximum = max();
        return m_value == maximum.m_value;
    }

    constexpr UuidVersion uuid::version() const noexcept {
        if (variant() != UuidVariant::Rfc9562)
            return UuidVersion::Unknown;

        const auto version = m_value[6] >> 4;

        if (version >= 1 && version <= 8)
            return static_cast<UuidVersion>(version);

        return UuidVersion::Unknown;
    }

    constexpr UuidVariant uuid::variant() const noexcept {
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
    /**
     * Provides hash support for mach::uuid in standard unordered containers.
     */
    template <>
    struct hash<mach::uuid> {
        /**
         * Computes a hash value for the specified UUID.
         *
         * @param value The UUID to hash.
         *
         * @return The computed hash value.
         *
         * @thread_safety This function is thread-safe.
         */
        std::size_t operator()(const mach::uuid& value) const noexcept {
            return value.hash();
        }
    };
}
