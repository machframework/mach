#include <mach/uuid.hpp>

#include <algorithm>
#include <cstring>
#include <ostream>

#include <boost/uuid/string_generator.hpp>
#include <boost/uuid/random_generator.hpp>
#include <boost/uuid/time_generator_v7.hpp>
#include <boost/uuid/uuid_io.hpp>

#include <nlohmann/json.hpp>

namespace mach
{
    namespace
    {
        std::array<std::uint8_t, 16> toBytes(
            const boost::uuids::uuid& value) noexcept {
            std::array<std::uint8_t, 16> bytes;
            std::memcpy(bytes.data(), value.begin(), bytes.size());

            return bytes;
        }
    }

    uuid uuid::v4()
    {
        static thread_local boost::uuids::random_generator generator;
        return uuid{ toBytes(generator()) };
    }

    uuid uuid::v7()
    {
        static thread_local boost::uuids::time_generator_v7 generator;
        return uuid{ toBytes(generator()) };
    }

    bool uuid::isValid(std::string_view value) noexcept {
        if (value.empty()) {
            return false;
        }

        if (value.front() == '{') {
            if (value.size() < 2 || value.back() != '}') {
                return false;
            }

            value.remove_prefix(1);
            value.remove_suffix(1);
        }

        if (value.size() == 32) {
            std::ptrdiff_t pos;
            boost::uuids::from_chars_error error;

            boost::uuids::string_generator generator;
            (void)generator(value.begin(), value.end(), pos, error);

            return error == boost::uuids::from_chars_error::none;
        }

        if (value.size() != 36) {
            return false;
        }

        boost::uuids::uuid result;

        const auto end = value.data() + value.size();
        const auto parsed = boost::uuids::from_chars(value.data(), end, result);

        return static_cast<bool>(parsed) && parsed.ptr == end;
    }

    uuid uuid::parse(std::string_view value)
    {
        boost::uuids::string_generator generator;

        return uuid{ toBytes(generator(value.begin(), value.end())) };
    }

    std::optional<uuid> uuid::tryParse(std::string_view value) noexcept
    {
        boost::uuids::string_generator generator;

        std::ptrdiff_t pos{};
        boost::uuids::from_chars_error error{};

        const auto result = generator(value.begin(), value.end(), pos, error);

        if (error != boost::uuids::from_chars_error::none)
            return std::nullopt;

        return uuid{ toBytes(result) };
    }

    std::string uuid::toString() const
    {
        boost::uuids::uuid value;
        std::copy(m_value.begin(), m_value.end(), value.begin());

        return boost::uuids::to_string(value);
    }

    std::ostream& operator<<(std::ostream& os, const uuid& value)
    {
        return os << value.toString();
    }

    void to_json(nlohmann::json& j, const uuid& value)
    {
        j = value.toString();
    }

    void from_json(const nlohmann::json& j, uuid& value)
    {
        value = uuid::parse(
            j.get_ref<const std::string&>());
    }

    std::size_t uuid::hash() const noexcept
    {
        boost::uuids::uuid value;
        std::copy(m_value.begin(), m_value.end(), value.begin());

        return boost::uuids::hash_value(value);
    }
}
