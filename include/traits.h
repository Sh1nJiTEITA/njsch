
// clang-format off
#include <type_traits>
#include <utility>

namespace nj::sch {
namespace detail {


template<typename T, typename = void>
struct IsPairLike : std::false_type{};

//! @brief Checks if some T has both first & second fields
template<typename T>
struct IsPairLike<T, std::void_t<decltype(std::declval<T>().first), 
                                 decltype(std::declval<T>().second)>> : std::true_type{};

template<typename T> 
inline constexpr bool IsPairLikeV = IsPairLike<T>::value;

template<typename Iterator> 
class IteratorValueExtractorTrait { 
    using RawDereferencedType = decltype( (*std::declval<Iterator>()) );
    using DereferencedType = std::remove_reference_t<RawDereferencedType>;
public:
    using ValueType = std::conditional_t<
        IsPairLikeV<DereferencedType>,
        std::remove_reference_t<decltype( (*std::declval<Iterator>()).second )>,
        DereferencedType
    >;

    static const ValueType* Extract(Iterator it, Iterator end) { 
        if (it == end) {
            return nullptr;
        }
        if constexpr (IsPairLikeV<DereferencedType>) { 
            return &(it->second);
        } else { 
            return &(*it);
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
