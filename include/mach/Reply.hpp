#pragma once

#include <optional>
#include <string>
#include <utility>

#include <mach/http/StatusCode.hpp>

namespace mach
{
    /**
     * Represents an HTTP response produced by a route handler.
     *
     * A reply contains an HTTP status code and, optionally, a response body.
     *
     * @tparam T The type of the response body. Use void for responses without a
     *           body.
     */
    template <typename T = void>
    class Reply {

    public:
        /// The type of the response body.
        using ValueType = T;

        /**
         * Initializes a reply with the specified status code and response body.
         *
         * @param statusCode The HTTP status code.
         * @param value The response body.
         */
        Reply(http::StatusCode statusCode, T value);

        /**
         * Initializes a reply with the specified status code and no response body.
         *
         * @param statusCode The HTTP status code.
         */
        explicit Reply(http::StatusCode statusCode);

        /**
         * Returns the HTTP status code.
         *
         * @return The HTTP status code.
         *
         * @thread_safety This function is thread-safe.
         */
        [[nodiscard]] http::StatusCode statusCode() const noexcept;

        /**
         * Returns the reply body.
         *
         * @return A const reference to the reply body.
         *
         * @throws std::bad_optional_access if the reply does not contain a value.
         *
         * @thread_safety This function is thread-safe.
         */
        [[nodiscard]] const T& value() const;

        /**
         * Determines whether the reply contains a body.
         *
         * @return True if the reply contains a body; otherwise, false.
         *
         * @thread_safety This function is thread-safe.
         */
        [[nodiscard]] bool hasValue() const noexcept;

    private:
        http::StatusCode m_statusCode;
        std::optional<T> m_value;
    };

    /**
     * Represents an HTTP response without a response body.
     */
    template <>
    class Reply<void> {
    public:
        /// The response body type.
        using ValueType = void;

        /**
         * Initializes a reply with the specified status code.
         *
         * @param statusCode The HTTP status code.
         */
        explicit Reply(http::StatusCode statusCode);

        /**
         * Initializes a reply with the specified status code and Location header.
         *
         * @param statusCode The HTTP status code.
         * @param location The Location header value.
         */
        Reply(http::StatusCode statusCode, std::string location);

        /**
         * Returns the HTTP status code.
         *
         * @return The HTTP status code.
         *
         * @thread_safety This function is thread-safe.
         */
        [[nodiscard]]
        http::StatusCode statusCode() const noexcept;

        /**
         * Determines whether the reply contains a response body.
         *
         * @return Always false.
         *
         * @thread_safety This function is thread-safe.
         */
        [[nodiscard]]
        bool hasValue() const noexcept;

        /**
         * Returns the Location header value associated with the reply, if any.
         *
         * @return The Location header value, or std::nullopt if none was set.
         */
        [[nodiscard]]
        const std::optional<std::string>& location() const noexcept;

    private:
        http::StatusCode m_statusCode;
        std::optional<std::string> m_location;
    };

    //==================================================
    // Implementation
    //==================================================

    template <typename T>
    Reply<T>::Reply(http::StatusCode statusCode, T value)
        : m_statusCode(statusCode), m_value(std::move(value)) {}

    template <typename T>
    Reply<T>::Reply(http::StatusCode statusCode) : m_statusCode(statusCode) {}

    template <typename T>
    http::StatusCode Reply<T>::statusCode() const noexcept {
        return m_statusCode;
    }

    template <typename T>
    const T& Reply<T>::value() const {
        return m_value.value();
    }

    template <typename T>
    bool Reply<T>::hasValue() const noexcept {
        return m_value.has_value();
    }

    inline Reply<>::Reply(http::StatusCode statusCode) : m_statusCode(statusCode) {}

    inline Reply<>::Reply(http::StatusCode statusCode, std::string location)
        : m_statusCode(statusCode), m_location(std::move(location)) {}

    inline http::StatusCode Reply<>::statusCode() const noexcept {
        return m_statusCode;
    }

    inline bool Reply<>::hasValue() const noexcept {
        return false;
    }

    inline const std::optional<std::string>& Reply<>::location() const noexcept {
        return m_location;
    }
}
