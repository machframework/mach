#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <compare>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include <mach/App.hpp>
#include <mach/AppBuilder.hpp>
#include <mach/Context.hpp>
#include <mach/Json.hpp>
#include <mach/Reply.hpp>
#include <mach/controllers/ControllerBase.hpp>
#include <mach/controllers/ControllerBuilder.hpp>
#include <mach/results/Results.hpp>
#include <mach/uuid.hpp>

#include <mach/detail/binding/RequestBinder.hpp>

#include "support/BeastHttpClient.hpp"
#include "support/TestRequestBuilder.hpp"

namespace
{
    using testing::http::BeastHttpClient;
    using testing::http::TestRequestBuilder;

    // -------------------------------------------------------------------------
    // Minimal API DTOs
    // -------------------------------------------------------------------------

    struct CreateUserRequest {
        std::string name;
        int age;
    };

    MACH_DEFINE_JSON(CreateUserRequest, name, age);

    struct UpdateScoreRequest {
        int score;
    };

    MACH_DEFINE_JSON(UpdateScoreRequest, score);

    // -------------------------------------------------------------------------
    // Controller DTO
    // -------------------------------------------------------------------------

    struct CreateControllerUserRequest {
        std::string name;
        int age;
    };

    MACH_DEFINE_JSON(CreateControllerUserRequest, name, age);

    class BindingController final : public mach::ControllerBase {
    public:
        inline static constexpr std::string_view route = "/binding/controller";

        static void configure(mach::ControllerBuilder<BindingController>& builder) {
            builder.mapGet("/no-body", &BindingController::noBody);

            builder.mapPost("/user", &BindingController::createUser);
        }

        mach::Reply<std::string> noBody() {
            return ok("no body");
        }

        mach::Reply<std::string> createUser(CreateControllerUserRequest request) {
            return ok(request.name + ":" + std::to_string(request.age));
        }
    };

    // -------------------------------------------------------------------------
    // Direct BodyBinder DTOs
    // -------------------------------------------------------------------------

    struct AddressDto {
        std::string city;
        std::string street;

        auto operator<=>(const AddressDto&) const = default;
    };

    MACH_DEFINE_JSON(AddressDto, city, street);

    struct UserDto {
        std::string name;
        AddressDto address;
    };

    MACH_DEFINE_JSON(UserDto, name, address);

    struct MoveOnlyDto {
        std::string name;
        int age;

        MoveOnlyDto() = default;

        MoveOnlyDto(const MoveOnlyDto&) = delete;
        MoveOnlyDto& operator=(const MoveOnlyDto&) = delete;

        MoveOnlyDto(MoveOnlyDto&&) = default;
        MoveOnlyDto& operator=(MoveOnlyDto&&) = default;
    };

    MACH_DEFINE_JSON(MoveOnlyDto, name, age);

    struct UuidDto {
        mach::uuid id;
    };

    MACH_DEFINE_JSON(UuidDto, id);

    // -------------------------------------------------------------------------
    // Server
    // -------------------------------------------------------------------------

    class BindingServer {
    public:
        BindingServer()
            : m_app(mach::AppBuilder().port(0).addController<BindingController>().build()) {
            registerEndpoints();

            m_thread = std::thread([this] {
                m_app.run();
            });

            waitUntilReady();
        }

        ~BindingServer() {
            m_app.stop();

            if (m_thread.joinable()) {
                m_thread.join();
            }
        }

        BindingServer(const BindingServer&) = delete;
        BindingServer& operator=(const BindingServer&) = delete;

        [[nodiscard]] std::uint16_t port() const noexcept {
            return m_app.port();
        }

    private:
        void registerEndpoints() {
            m_app.mapGet("/binding/no-body", [] {
                return mach::ok("no body");
            });

            m_app.mapPost("/binding/user", [](CreateUserRequest request) {
                return mach::ok(request.name + ":" + std::to_string(request.age));
            });

            m_app.mapPost("/binding/integer", [](int value) {
                return mach::ok(value);
            });

            m_app.mapPost("/binding/string", [](std::string value) {
                return mach::ok(std::move(value));
            });

            m_app.mapPut("/binding/score", [](mach::Context&, UpdateScoreRequest request) {
                return mach::ok(request.score);
            });
        }

        void waitUntilReady() {
            constexpr int attempts = 100;

            for (int i = 0; i < attempts; ++i) {
                try {
                    const auto port = m_app.port();
                    if (port == 0) {
                        std::this_thread::sleep_for(std::chrono::milliseconds(10));
                        continue;
                    }

                    BeastHttpClient client("127.0.0.1", port);
                    (void)client.get("/binding/no-body");
                    return;
                } catch (...) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(10));
                }
            }

            throw std::runtime_error("Mach binding test server failed to start");
        }

        mach::App m_app;
        std::thread m_thread;
    };

    BindingServer& bindingServer() {
        static BindingServer server;
        return server;
    }

    BeastHttpClient& httpClient() {
        static BeastHttpClient client("127.0.0.1", bindingServer().port());
        return client;
    }

    void ensureServerRunning() {
        (void)bindingServer();
    }

    BeastHttpClient::Headers jsonHeaders() {
        return {{"Content-Type", "application/json"}};
    }

    mach::Context makeJsonContext(std::string body) {
        return TestRequestBuilder{}
            .method(mach::http::Method::Post)
            .header("Content-Type", "application/json")
            .body(std::move(body))
            .build();
    }
}

// -----------------------------------------------------------------------------
// Content-Type
// -----------------------------------------------------------------------------

TEST_CASE("Body binding validates Content-Type") {
    ensureServerRunning();

    SECTION("No body parameter does not require Content-Type") {
        const auto response = httpClient().get("/binding/no-body");

        REQUIRE(response.statusCode() == 200);
        REQUIRE(response.body() == "no body");
    }

    SECTION("No body parameter ignores unrelated Content-Type") {
        const auto response =
            httpClient().get("/binding/no-body", {{"Content-Type", "text/plain"}});

        REQUIRE(response.statusCode() == 200);
    }

    SECTION("application/json is accepted") {
        const auto response =
            httpClient().post("/binding/user", R"({"name":"Asaf","age":18})", jsonHeaders());

        REQUIRE(response.statusCode() == 200);
        REQUIRE(response.body() == "Asaf:18");
    }

    SECTION("application/json with charset is accepted") {
        const auto response = httpClient().post(
            "/binding/user",
            R"({"name":"Asaf","age":18})",
            {{"Content-Type", "application/json; charset=utf-8"}});

        REQUIRE(response.statusCode() == 200);
    }

    SECTION("Missing Content-Type is rejected") {
        const auto response = httpClient().post("/binding/user", R"({"name":"Asaf","age":18})");

        REQUIRE(response.statusCode() == 415);
    }

    SECTION("text/plain is rejected") {
        const auto response = httpClient().post(
            "/binding/user",
            R"({"name":"Asaf","age":18})",
            {{"Content-Type", "text/plain"}});

        REQUIRE(response.statusCode() == 415);
    }

    SECTION("application/xml is rejected") {
        const auto response = httpClient().post(
            "/binding/user",
            R"({"name":"Asaf","age":18})",
            {{"Content-Type", "application/xml"}});

        REQUIRE(response.statusCode() == 415);
    }

    SECTION("Structured JSON media type is rejected") {
        const auto response = httpClient().post(
            "/binding/user",
            R"({"name":"Asaf","age":18})",
            {{"Content-Type", "application/vnd.mach+json"}});

        REQUIRE(response.statusCode() == 415);
    }
}

// -----------------------------------------------------------------------------
// Invalid JSON
// -----------------------------------------------------------------------------

TEST_CASE("Body binding rejects invalid JSON bodies") {
    ensureServerRunning();

    SECTION("Malformed JSON") {
        const auto response =
            httpClient().post("/binding/user", R"({"name":"Asaf","age":18)", jsonHeaders());

        REQUIRE(response.statusCode() == 400);
    }

    SECTION("Incorrect field type") {
        const auto response = httpClient().post(
            "/binding/user",
            R"({"name":"Asaf","age":"eighteen"})",
            jsonHeaders());

        REQUIRE(response.statusCode() == 400);
    }

    SECTION("Missing required field") {
        const auto response =
            httpClient().post("/binding/user", R"({"name":"Asaf"})", jsonHeaders());

        REQUIRE(response.statusCode() == 400);
    }
}

// -----------------------------------------------------------------------------
// Primitive values
// -----------------------------------------------------------------------------

TEST_CASE("Body binding supports primitive JSON values") {
    ensureServerRunning();

    SECTION("Integer") {
        const auto response = httpClient().post("/binding/integer", "42", jsonHeaders());

        REQUIRE(response.statusCode() == 200);
        REQUIRE(response.body() == "42");
    }

    SECTION("Integer requires JSON Content-Type") {
        const auto response =
            httpClient().post("/binding/integer", "42", {{"Content-Type", "text/plain"}});

        REQUIRE(response.statusCode() == 415);
    }

    SECTION("JSON string") {
        const auto response = httpClient().post("/binding/string", R"("hello")", jsonHeaders());

        REQUIRE(response.statusCode() == 200);
        REQUIRE(response.body() == "hello");
    }

    SECTION("Unquoted string is invalid JSON") {
        const auto response = httpClient().post("/binding/string", "hello", jsonHeaders());

        REQUIRE(response.statusCode() == 400);
    }

    SECTION("Raw string with text/plain is rejected") {
        const auto response =
            httpClient().post("/binding/string", "hello", {{"Content-Type", "text/plain"}});

        REQUIRE(response.statusCode() == 415);
    }
}

// -----------------------------------------------------------------------------
// Context + body
// -----------------------------------------------------------------------------

TEST_CASE("Body binding works alongside Context parameters") {
    ensureServerRunning();

    SECTION("Valid JSON") {
        const auto response = httpClient().put("/binding/score", R"({"score":100})", jsonHeaders());

        REQUIRE(response.statusCode() == 200);
        REQUIRE(response.body() == "100");
    }

    SECTION("Unsupported Content-Type") {
        const auto response = httpClient().put(
            "/binding/score",
            R"({"score":100})",
            {{"Content-Type", "text/plain"}});

        REQUIRE(response.statusCode() == 415);
    }
}

// -----------------------------------------------------------------------------
// Controller binding
// -----------------------------------------------------------------------------

TEST_CASE("Controller action parameters use body binding") {
    ensureServerRunning();

    SECTION("No body parameter needs no Content-Type") {
        const auto response = httpClient().get("/binding/controller/no-body");

        REQUIRE(response.statusCode() == 200);
        REQUIRE(response.body() == "no body");
    }

    SECTION("DTO body is bound before invocation") {
        const auto response = httpClient().post(
            "/binding/controller/user",
            R"({"name":"Asaf","age":18})",
            jsonHeaders());

        REQUIRE(response.statusCode() == 200);
        REQUIRE(response.body() == "Asaf:18");
    }

    SECTION("Missing Content-Type is rejected") {
        const auto response =
            httpClient().post("/binding/controller/user", R"({"name":"Asaf","age":18})");

        REQUIRE(response.statusCode() == 415);
    }

    SECTION("Unsupported Content-Type is rejected") {
        const auto response = httpClient().post(
            "/binding/controller/user",
            R"({"name":"Asaf","age":18})",
            {{"Content-Type", "text/plain"}});

        REQUIRE(response.statusCode() == 415);
    }

    SECTION("Malformed JSON is rejected") {
        const auto response = httpClient().post(
            "/binding/controller/user",
            R"({"name":"Asaf","age":18)",
            jsonHeaders());

        REQUIRE(response.statusCode() == 400);
    }

    SECTION("Incorrect field type is rejected") {
        const auto response = httpClient().post(
            "/binding/controller/user",
            R"({"name":"Asaf","age":"eighteen"})",
            jsonHeaders());

        REQUIRE(response.statusCode() == 400);
    }

    SECTION("Missing field is rejected") {
        const auto response =
            httpClient().post("/binding/controller/user", R"({"name":"Asaf"})", jsonHeaders());

        REQUIRE(response.statusCode() == 400);
    }
}

// -----------------------------------------------------------------------------
// Structured values
// -----------------------------------------------------------------------------

TEST_CASE("BodyBinder supports structured object binding") {
    mach::detail::binding::RequestBinder binder;

    SECTION("Nested object") {
        auto context = makeJsonContext(R"({
                    "name": "Asaf",
                    "email": "ignored@example.com",
                    "address": {
                        "country": "Israel",
                        "city": "Gedera",
                        "street": "Herzl",
                        "houseNumber": 12
                    }
                })");

        const auto dto = binder.bind<UserDto>(context.request);

        REQUIRE(dto.name == "Asaf");
        REQUIRE(dto.address.city == "Gedera");
        REQUIRE(dto.address.street == "Herzl");
    }

    SECTION("Vector") {
        auto context = makeJsonContext(R"([
                    {
                        "city": "Gedera",
                        "street": "Herzl"
                    },
                    {
                        "city": "Tel Aviv",
                        "street": "Rothschild Boulevard"
                    },
                    {
                        "city": "Jerusalem",
                        "street": "Jaffa Street"
                    }
                ])");

        const auto addresses = binder.bind<std::vector<AddressDto>>(context.request);

        REQUIRE(addresses.size() == 3);
        REQUIRE(addresses.front().city == "Gedera");
    }

    SECTION("Set") {
        auto context = makeJsonContext(R"([
                    {
                        "city": "Gedera",
                        "street": "Herzl"
                    },
                    {
                        "city": "Tel Aviv",
                        "street": "Rothschild Boulevard"
                    }
                ])");

        const auto addresses = binder.bind<std::set<AddressDto>>(context.request);

        REQUIRE(addresses.size() == 2);
    }

    SECTION("Map") {
        auto context = makeJsonContext(R"({
                    "home": {
                        "city": "Gedera",
                        "street": "Herzl"
                    },
                    "work": {
                        "city": "Tel Aviv",
                        "street": "Rothschild Boulevard"
                    },
                    "parents": {
                        "city": "Haifa",
                        "street": "HaNassi Boulevard"
                    }
                })");

        const auto addresses = binder.bind<std::map<std::string, AddressDto>>(context.request);

        REQUIRE(addresses.size() == 3);
        REQUIRE(addresses.at("home").city == "Gedera");
    }
}

// -----------------------------------------------------------------------------
// UUID binding
// -----------------------------------------------------------------------------

TEST_CASE("BodyBinder supports UUID fields") {
    mach::detail::binding::RequestBinder binder;

    SECTION("Valid UUID") {
        auto context = makeJsonContext(R"({"id":"3EA0B3B7-0CC3-4A9C-BC6E-4F85C8619573"})");

        const auto dto = binder.bind<UuidDto>(context.request);

        REQUIRE(dto.id.toString() == "3ea0b3b7-0cc3-4a9c-bc6e-4f85c8619573");
    }

    SECTION("Malformed UUID") {
        auto context = makeJsonContext(R"({"id":"invalid"})");

        REQUIRE_THROWS(binder.bind<UuidDto>(context.request));
    }

    SECTION("Incorrect JSON type") {
        auto context = makeJsonContext(R"({"id":42})");

        REQUIRE_THROWS(binder.bind<UuidDto>(context.request));
    }

    SECTION("Missing UUID field") {
        auto context = makeJsonContext(R"({})");

        REQUIRE_THROWS(binder.bind<UuidDto>(context.request));
    }
}

// -----------------------------------------------------------------------------
// Move-only DTOs
// -----------------------------------------------------------------------------

TEST_CASE("BodyBinder supports move-only DTOs") {
    mach::detail::binding::RequestBinder binder;

    auto context = makeJsonContext(R"({
                "name": "Asaf",
                "age": 18
            })");

    auto dto = binder.bind<MoveOnlyDto>(context.request);

    REQUIRE(dto.name == "Asaf");
    REQUIRE(dto.age == 18);
}
