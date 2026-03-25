#pragma once

// clang-format off
#include <functional>
#include <tuple>
#include <type_traits>

namespace nj::sch {

namespace detail { 

template<typename T> 
constexpr bool IsCallableValid(const T& callable) { 
    if constexpr (std::is_pointer_v<T> || std::is_member_pointer_v<T>) {
        return callable != nullptr;
    } 
    return true; 
}


//! @class Validator Represents single unit for validating some value tagged 
//! with Tag
//! @details On this level no checks for same value inside validation value 
//! is provided, so each func inside validate_chain can have any number of 
//! input args, but must return bool -> this is the only condition on creation
template <auto Tag, typename... Callable> 
struct Validator {
    //! @brief Some compile time tag to capture it out of this struct from other
    //! place
    constexpr static auto tag = Tag;

    //! @brief Storing multiple validators for current tagged value
    //! @details Each validator inside tuple will be hardcoded inside binary.
    //! Will be used with checking if value is valid
    const std::tuple<Callable...> validate_chain;

    //! @brief Invokes chained validation
    //! @param args Arguments to pass to callables
    //! @tparam Args Type args
    //! @return Validation status. True is ok, false otherwise
    template <typename... Args>  
    bool operator()(Args&&... args) const {
        return std::apply(
            [&](const auto&... validation_function) {
                static_assert(
                    (std::is_invocable_r_v<bool, 
                                           std::remove_reference_t<decltype(validation_function)>, 
                                           Args...> && ...), 
                    "Some of validation functions does not return bool"
                );
                return ((!IsCallableValid(validation_function) || std::invoke(validation_function, args...)) && ...);
            },
            validate_chain
        );
    }

    constexpr operator bool() const {
        return std::tuple_size_v<decltype(validate_chain)>;
    }
};

template<typename ...Validators>
struct ValidatorComposition : public Validators... { 
    //! @brief Compile time nodes size to take it from outside
    constexpr static auto node_size = sizeof...(Validators);

    //! @brief Default ctor
    template<typename ...InputValidators>
    constexpr ValidatorComposition (InputValidators&& ...nodes) 
        : Validators{std::forward<InputValidators>(nodes)} ... {}
    
    //! @brief Gets an ordered by declaration array of input nodes
    constexpr static auto Tags() { return std::array{ Validators::tag... }; }

    //! @brief Get part of this class
    template<auto Tag, typename... Callables>
    constexpr static const auto& GetValidator(const Validator<Tag,  Callables...>& node) { 
        return node;
    }

    //! @brief Get validator function from chain by its index
    template<auto Tag, auto Index>
    constexpr const auto& ValidatorFunction() const { return std::get<Index>(GetValidator<Tag>(*this).validate_chain); }

    //! @brief Get validator
    template<auto Tag>
    constexpr const auto& Validator() const { return GetValidator<Tag>(*this); }

    //! @brief Validate input args by some validation function from node's chain
    //! @details Basically this method get's validation function and invokes it 
    //! with input args
    template<auto Tag, auto Index, typename ...Args>
    bool Validate(const Args& ...args) const { 
        const auto& func = ValidatorFunction<Tag, Index>();
        return std::invoke(func, args...);
    }

    //! @brief Validate input args by some validator from this instance
    //! @details Basically this method get's whole validator and invokes it 
    //! with input args
    template<auto Tag, typename ...Args>
    bool Validate(const Args& ...args) const { 
        const auto& validator = Validator<Tag>();
        return std::invoke(validator, args...);
    }
    
    //! @brief Gets some object to validate and invokes validation for each 
    //! node inside instance and return if any validation succeeds
    template<typename Validatable, typename ...Args>
    bool Validate(const Validatable& v, const Args& ...args) const { 
        return (Validate<Validators::tag>(v, args...) || ...);
    }

    //! @brief Gets some object to validate and invokes validation for each 
    //! node inside instance and return if any validation succeeds. Filters 
    //! validators by choice function which should represent if validatable tag
    //! is the same as its iteration, in this case invokes check
    template<typename Validatable, typename TagChoiceCallable, typename ...Args>
    bool Validate(const Validatable& v, const TagChoiceCallable& choice, const Args& ...args) const { 
        return ((std::invoke(choice, v, Validators::tag) && Validate<Validators::tag>(v, args...)) || ...);
    }
};

}

template<auto Tag, typename... Callables>
constexpr auto Validator(Callables&&... f) {
    return detail::Validator<Tag, std::decay_t<Callables>...>{ 
        std::make_tuple(std::forward<Callables>(f)...)
    };
}

template<typename... Validators>
constexpr auto Validator(Validators&&... validators) {
    return detail::ValidatorComposition<std::decay_t<Validators>...>{ 
        std::forward<Validators>(validators)... 
    };
}

template <typename... ValidatorsLhs, typename... ValidatorsRhs>
constexpr auto operator|(const detail::ValidatorComposition<ValidatorsLhs...>& lhs, 
                         const detail::ValidatorComposition<ValidatorsRhs...>& rhs) {
    return detail::ValidatorComposition<ValidatorsLhs..., ValidatorsRhs...>{ 
        static_cast<const ValidatorsLhs&>(lhs)..., 
        static_cast<const ValidatorsRhs&>(rhs)... 
    };
}

}; // namespace nj::sch
