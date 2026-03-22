#pragma once

// clang-format off

#include <utility>

#include "validator.h"

namespace nj::sch {

namespace detail { 

template <typename Validatable, typename Key>
struct FieldExtractor {
    static auto Extract(const Validatable& v, const Key& key) {
        auto it = v.find(key);
        using ValueType = std::remove_reference_t<decltype(*it)>;
        if (it != v.end()) {
            return static_cast<const ValueType*>(&*it);
        }
        return static_cast<const ValueType*>(nullptr);
    }
};

template<typename Key, typename Validation, typename ...Extensions>
struct Field : public Extensions... {
    //! Key with which this field will be bound to
    const Key key;

    //! Presence type
    const bool required;

    //! Stores validator for each type if type was set before
    const Validation validation;

    constexpr Field(Key key, bool required, Validation validation, Extensions&&... exts) 
        : Extensions{std::forward<Extensions>(exts)}...
        , key { key }
        , required{ required }
        , validation{ validation }
    {}
    
    template<typename Validatable, typename ...Args>
    bool Validate(const Validatable& v, Args&&...args) const {
        return validation.Validate(v, std::forward<Args>(args)...);
    }

    template<typename Validatable, typename ...Args>
    bool ValidateIn(const Validatable& v, Args&&...args) const {
        // Delegate the finding logic completely to the Extractor trait!
        if (auto found_ptr = detail::FieldExtractor<Validatable, Key>::Extract(v, key)) { 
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
    return detail::Field(std::forward<Key>(key), required, std::move(validation), std::forward<Extensions>(exts)...);
}

template<auto Tag, typename Key, typename ...Callable, typename ...Extensions> 
constexpr auto Field(
    Key&& key, 
    bool required, 
    detail::Validator<Tag, Callable...> validator,
    Extensions&& ...exts 
) { 
    return Field(key, required, Validator(validator), std::forward<Extensions>(exts)...);
}


}







