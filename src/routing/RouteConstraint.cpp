#include <mach/detail/routing/RouteConstraint.hpp>

#include <charconv>

#include <mach/uuid.hpp>

namespace
{
    bool isInt(std::string_view value) {
        if (value.empty()) {
            return false;
        }

        int result;

        auto [ptr, ec] = std::from_chars(value.data(), value.data() + value.size(), result);

        return ec == std::errc{} && ptr == value.data() + value.size();
    }

    bool isUuid(std::string_view value) {
        return mach::uuid::isValid(value);
    }
}

namespace mach::detail::routing
{
    std::string_view toString(RouteConstraint constraint) {
        switch (constraint) {
        case RouteConstraint::Int:
            return "int";

        case RouteConstraint::Uuid:
            return "uuid";

        default:
            return "string";
        }
    }

    std::optional<RouteConstraint> toRouteConstraint(std::string_view value) {
        if (value == "int") {
            return RouteConstraint::Int;
        }
        if (value == "string") {
            return RouteConstraint::String;
        }
        if (value == "uuid") {
            return RouteConstraint::Uuid;
        }

        return std::nullopt;
    }

    bool satisfiesConstraint(std::string_view value, RouteConstraint constraint) {
        switch (constraint) {
        case RouteConstraint::Int:
            return isInt(value);

        case RouteConstraint::Uuid:
            return isUuid(value);

        case RouteConstraint::String:
            return false;
        }

        return false;
    }
}
