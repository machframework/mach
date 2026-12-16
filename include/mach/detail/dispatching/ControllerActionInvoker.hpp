#pragma once

#include <functional>
#include <tuple>
#include <utility>

#include <nlohmann/json.hpp>

#include <mach/Response.hpp>
#include <mach/ValidationBuilder.hpp>
#include <mach/exceptions/BadRequestException.hpp>

#include <mach/detail/binding/BindingConcepts.hpp>
#include <mach/detail/binding/BindingTraits.hpp>
#include <mach/detail/binding/RequestBinder.hpp>
#include <mach/detail/binding/JsonConcepts.hpp>
#include <mach/detail/controllers/ControllerTraits.hpp>
#include <mach/detail/dispatching/IEndpointInvoker.hpp>
#include <mach/detail/results/ResultTraits.hpp>
#include <mach/detail/serialization/Serializer.hpp>
#include <mach/detail/validation/ValidationUtils.hpp>

namespace mach::detail::dispatching
{
    template <typename TController, typename TResult, typename... TArgs>
    class ControllerActionInvoker final : public IEndpointInvoker {
        static_assert(
            mach::detail::controllers::MachController<TController>,
            "Mach error: ControllerActionInvoker requires a valid controller type.");

        static_assert(
            mach::detail::results::traits::ReplyResult<TResult>,
            "Mach error: ControllerActionInvoker requires a Reply result type.");

    public:
        using Action = TResult (TController::*)(TArgs...);
        using ArgsTuple = std::tuple<TArgs...>;

        explicit ControllerActionInvoker(Action action) : m_action(action) {}

        void invoke(RequestExecution& execution) override;

    private:
        Action m_action;

        static constexpr bool usesExplicitBindings = (binding::BindingArgument<TArgs> || ...);

        template <typename T>
        static decltype(auto) resolveArgument(
            mach::Context& context,
            binding::RequestBinder& binder);
    };

    template <typename TController, typename TResult, typename... TArgs>
    void ControllerActionInvoker<TController, TResult, TArgs...>::invoke(
        RequestExecution& execution) {
        auto& context = execution.context;

        auto& controller = execution.scope.resolve<TController>();
        controller.setContext(context);

        constexpr std::size_t parameterCount = sizeof...(TArgs);

        TResult res = [&]() -> TResult {
            if constexpr (usesExplicitBindings) {
                static_assert(
                    ((binding::Binding<TArgs> && std::same_as<TArgs, std::remove_cvref_t<TArgs>>) &&
                     ...),
                    "Action arguments must be unqualified binding types passed by value.");

                auto& binder = execution.scope.resolve<binding::RequestBinder>();

                std::tuple<TArgs...> args{resolveArgument<TArgs>(execution.context, binder)...};

                return std::apply(
                    [&](auto&&... unpackedArgs) -> TResult {
                        return std::invoke(
                            m_action,
                            controller,
                            std::forward<decltype(unpackedArgs)>(unpackedArgs)...);
                    },
                    std::move(args));

            } else if constexpr (parameterCount == 0) {
                return std::invoke(m_action, controller);

            } else {
                // Legacy binding: the request body is the action's only parameter.
                static_assert(
                    parameterCount == 1,
                    "Mach error: legacy controller actions must accept at most one body "
                    "parameter.");

                using DeclaredBodyType = std::tuple_element_t<0, std::tuple<TArgs...>>;
                using BodyType = std::remove_cvref_t<DeclaredBodyType>;

                constexpr bool passedByValue = std::same_as<DeclaredBodyType, BodyType>;
                constexpr bool jsonDeserializable = binding::JsonDeserializable<BodyType>;

                static_assert(
                    passedByValue,
                    "Mach error: controller action body parameter must be passed by value.");

                static_assert(
                    jsonDeserializable,
                    "Mach error: controller action parameter must be deserializable from JSON.");

                if constexpr (passedByValue && jsonDeserializable) {
                    auto& binder = execution.scope.resolve<binding::RequestBinder>();
                    BodyType body = binder.bind<BodyType>(execution.context.request);

                    if constexpr (requires(mach::ValidationBuilder<BodyType>& builder) {
                                      { body.validate(builder) } -> std::same_as<void>;
                                  }) {
                        mach::ValidationBuilder<BodyType> validationBuilder;
                        validation::ValidationResult validationResult;

                        body.validate(validationBuilder);
                        validationBuilder.validate(body, validationResult);

                        if (validationResult.hasErrors()) {
                            throw BadRequestException(makeValidationError(validationResult));
                        }
                    }

                    return std::invoke(m_action, controller, std::move(body));
                }
            }
        }();

        context.response.status(res.statusCode());
        if constexpr (requires { res.location(); }) {
            if (const auto& location = res.location(); location) {
                context.response.setLocation(*location);
            }
        }

        using ValueType = TResult::ValueType;

        if constexpr (!std::same_as<ValueType, void>) {
            if (res.hasValue()) {
                context.response.body(serialization::Serializer::serialize(res.value()));
            }
        }
    }

    template <typename THandler, typename TResult, typename... TArgs>
    template <typename T>
    decltype(auto) ControllerActionInvoker<THandler, TResult, TArgs...>::resolveArgument(
        mach::Context& context,
        binding::RequestBinder& binder) {
        static_assert(
            binding::Binding<T>,
            "Action argument must be a binding type.");

        return binder.bind<T>(context.request);
    }

    template <typename TController, typename TResult, typename TArgsTuple>
    struct ControllerActionInvokerFromTuple;

    template <typename TController, typename TResult, typename... TArgs>
    struct ControllerActionInvokerFromTuple<TController, TResult, std::tuple<TArgs...>> {
        using Type = ControllerActionInvoker<TController, TResult, TArgs...>;
    };
}
