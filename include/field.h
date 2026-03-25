#pragma once

// clang-format off

#include <utility>
#include <nlohmann/json.hpp>

#include "validator.h"
#include "traits.h"

namespace nj::sch {

namespace detail { 

template<typename Key, typename Validation, typename ...Extensions>
struct Field : public Extensions... {
    //! Key with which this field will be bound to
    const Key key;

    //! Presence type
    const bool required;

    //! Stores validator for each type if type was set before
    const Validation validation;

    template<typename InputKey, typename ...InputExtensions>
    constexpr Field(InputKey&& key, bool required, Validation validation, InputExtensions&&... exts) 
        : Extensions{std::forward<InputExtensions>(exts)}...
        , key { std::forward<InputKey>(key) }
        , required{ required }
        , validation{ validation }
    {}
    
    template<typename Validatable, typename ...Args>
    bool Validate(const Validatable& v, Args&&...args) const {
        return validation.Validate(v, std::forward<Args>(args)...);
    }

    template<typename Validatable, typename ...Args>
    bool operator()(const Validatable& v, const Args& ...args) { 
        return Validate(v, args...);
    }

    template<typename Validatable, typename ...Args>
    bool ValidateIn(const Validatable& v, Args&&...args) const {
        using Extractor = detail::FieldExtractorTrait<Validatable, Key>;
        // static_assert(std::is_same_v<Extractor::ValueType, >);
        if (auto found_ptr = Extractor::Extract(v, key)) { 
            return Validate(*found_ptr, std::forward<Args>(args)...);
        }
        return !required;
    }
};

}


template<typename Key, typename ...Nodes, typename ...Extensions> 
constexpr auto Field(
    Key&& key, 
    bool required, 
    detail::ValidatorComposition<Nodes...> validation,
    Extensions&& ...exts 
) { 
    using ValidationType = decltype(validation);
    return detail::Field<Key, ValidationType, Extensions...>(
        std::forward<Key>(key), 
        required, 
        std::move(validation), 
        std::forward<Extensions>(exts)...
    );
}

template<auto Tag, typename Key, typename ...Callable, typename ...Extensions> 
constexpr auto Field(
    Key&& key, 
    bool required, 
    detail::Validator<Tag, Callable...> validator,
    Extensions&& ...exts 
) { 
    return Field(
        std::forward<Key>(key), 
        required, 
        Validator(validator), 
        std::forward<Extensions>(exts)...
    );
}


}







