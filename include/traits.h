
// clang-format off
#include <type_traits>
namespace nj::sch {
namespace detail {

template <typename Validatable, typename Key> 
struct FieldExtractor {
    static auto Extract(const Validatable& v, const Key& key) {
        auto it = v.find(key);
        using ValueType = std::remove_reference<decltype(*it)>;
        if (it != v.end()) {
            return static_cast<const ValueType*>(&(*it));
        }
        return static_cast<const ValueType*>(nullptr);
    }
};


} // namespace detail

} // namespace nj::sch
