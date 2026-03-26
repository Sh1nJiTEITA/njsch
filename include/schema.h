#pragma once

// clang-format off

#include <tuple>
namespace nj::sch {

namespace detail { 


template<typename ...Fields>
struct Schema {
    const std::tuple<Fields...> fields;
    
    template<typename ...InputFields> 
    constexpr Schema(InputFields&&... fields) 
        : fields { std::make_tuple(std::forward<InputFields>(fields)...) } {}

    
    template<typename Validatable, typename ...Args>
    bool Validate(const Validatable& v, const Args& ...args) { 
        return std::apply([&](const auto& ...fields){
            return (fields.ValidateIn(v, args...) && ...);
        }, fields);
    }

    template<typename Validatable, typename ...Args>
    bool operator()(const Validatable& v, const Args& ...args) { 
        return Validate(v, args...);
    }
};



}


template<typename ...Fields>
auto Schema(Fields&& ...fields) { 
    // Use the constructor, not designated initialization
    return detail::Schema<std::decay_t<Fields>...>(std::forward<Fields>(fields)...);
}





}





