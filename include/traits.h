
// clang-format off
#include <type_traits>
#include <utility>

namespace nj::sch {
namespace detail {


//! @brief Dummy pair condition
template<typename T>
struct IsPair : std::false_type {};

//! @brief Current pair condition
template<typename U, typename V>
struct IsPair<std::pair<U, V>> : std::true_type {};

//! @brief Function pair condition
template<typename T> 
inline constexpr bool IsPairV = IsPair<T>::value;


template<typename T, typename = void>
struct IsPairLike : std::false_type{};

template<typename T>
struct IsPairLike<T, std::void_t<decltype(std::declval<T>().first), 
                                 decltype(std::declval<T>().second)>>: std::true_type{};
template<typename T> 
inline constexpr bool IsPairLikeV = IsPairLike<T>::value;

template<typename Iterator> 
class IteratorValueExtractorTrait { 
    using DereferencedType = std::remove_reference_t<decltype(*std::declval<Iterator>())>;

public:
    using ValueType = std::conditional_t<
        IsPairLikeV<DereferencedType>,
        std::remove_reference_t<decltype(std::declval<Iterator>().second)>,
        DereferencedType
    >;

    static auto Extract(Iterator it, Iterator end) { 
        
        if constexpr (IsPairLikeV<DereferencedType>) { 
            using ValueType = std::remove_reference_t<decltype(it->second)>;
            if (it == end) {
                return static_cast<const ValueType*>(nullptr);
            }
            return static_cast<const ValueType*>(&(it->second));
        } else { 
            using ValueType = DereferencedType;
            if (it == end) {
                return static_cast<const ValueType*>(nullptr);
            }
            return static_cast<const ValueType*>(&(*it));
            
        }
    
    }
};

template <typename Validatable, typename Key> 
struct FieldExtractorTrait {
    static auto Extract(const Validatable& v, const Key& key) {
        auto it = v.find(key);
        auto end = v.end();
        using IteratorType = decltype(it);
        return IteratorValueExtractorTrait<IteratorType>::Extract(it, end);
    }
};









} // namespace detail

} // namespace nj::sch
