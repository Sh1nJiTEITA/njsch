#include <gtest/gtest.h>
#include <string>
#include <string_view>
#include <map>

#include "field.h"

using namespace nj::sch;

// ============================================================================
// MOCKS & SETUP
// ============================================================================

enum class FieldTag { IntVal, StringVal };

struct MockValue {
    int int_val = 0;
    std::string str_val = "";
};

// Using a standard map to perfectly emulate an object with .find() and .end()
using MockJsonObject = std::map<std::string, MockValue, std::less<>>;
using MockJsonPair = std::pair<const std::string, MockValue>;

// A dummy Extension to test compile-time Mixins
struct DescriptionExt {
    std::string_view desc;
};

// ============================================================================
// TESTS
// ============================================================================

//! @brief Tests if the Field correctly initializes its properties and inherits
//! compile-time extensions (mixins) like DescriptionExt.
TEST(FieldTest, InitializationAndExtensions) {
    auto f = Field(
        std::string_view("user_id"), 
        true, 
        Validator<FieldTag::IntVal>([](const int& p) { return p > 0; }),
        DescriptionExt{"The unique identifier for the user"} // Pass our extension
    );

    // Verify core properties
    EXPECT_EQ(f.key, "user_id");
    EXPECT_TRUE(f.required);
    
    // Verify the Extension was correctly inherited and instantiated
    EXPECT_EQ(f.desc, "The unique identifier for the user");
}

//! @brief Tests strict validation logic for REQUIRED fields.
//! A required field must fail if the key is missing from the container, 
//! or if the value fails the inner validation constraints.
TEST(FieldTest, RequiredFieldLogic) {
    auto f = Field(
        std::string_view("age"), 
        true, // required = true
        Validator<FieldTag::IntVal>([](const int& p) { return p >= 18; })
    );

    MockJsonObject json_obj;

    // SCENARIO 1: Key is completely missing -> FAILS (because it is required)
    EXPECT_FALSE(f.ValidateIn(json_obj));

    // SCENARIO 2: Key is present, but validation fails -> FAILS
    // json_obj["age"] = MockValue{15, ""}; // Under 18
    // EXPECT_FALSE(f.ValidateIn(json_obj));

    // SCENARIO 3: Key is present, and validation succeeds -> PASSES
    // json_obj["age"] = MockValue{25, ""}; // Over 18
    // EXPECT_TRUE(f.ValidateIn(json_obj));
}
//
// //! @brief Tests the forgiving validation logic for OPTIONAL fields.
// //! An optional field must pass if the key is entirely missing. However, 
// //! if the key IS present, it must strictly pass the validation constraints.
// TEST(FieldTest, OptionalFieldLogic) {
//     auto f = Field(
//         std::string_view("nickname"), 
//         false, // required = false
//         Validator<FieldTag::StringVal>([](const MockJsonPair& p) { return p.second.str_val.length() > 3; })
//     );
//
//     MockJsonObject json_obj;
//
//     // SCENARIO 1: Key is completely missing -> PASSES (because it is optional)
//     EXPECT_TRUE(f.ValidateIn(json_obj));
//
//     // SCENARIO 2: Key is present, but validation fails -> FAILS
//     json_obj["nickname"] = MockValue{0, "Al"}; // Too short!
//     EXPECT_FALSE(f.ValidateIn(json_obj));
//
//     // SCENARIO 3: Key is present, and validation succeeds -> PASSES
//     json_obj["nickname"] = MockValue{0, "Alex"}; // Valid
//     EXPECT_TRUE(f.ValidateIn(json_obj));
// }
//
// // ============================================================================
// // CUSTOM EXTRACTOR TRAIT TEST
// // ============================================================================
//
// // A completely custom object that DOES NOT have .find() or .end()
// struct CustomUserRecord {
//     int id = 0;
//     bool is_id_set = false;
// };
//
// // We specialize the FieldExtractor trait for our CustomUserRecord!
// namespace nj::sch::detail {
//     template <typename Key>
//     struct FieldExtractorTrait<CustomUserRecord, Key> {
//         static const int* Extract(const CustomUserRecord& record, const Key& key) {
//             // Custom extraction logic: check flag and key name
//             if (key == "user_id" && record.is_id_set) {
//                 return &record.id; // Return pointer to the actual data
//             }
//             return nullptr; // Return null if missing/not set
//         }
//     };
// }
//
// //! @brief Demonstrates and tests how a user can specialize the FieldExtractor 
// //! trait to support validating totally custom objects that don't use .find().
// TEST(FieldTest, CustomExtractorTraitSpecialization) {
//
//     auto f = Field(
//         std::string_view("user_id"), 
//         true, // required
//         Validator<FieldTag::IntVal>([](int extracted_id) { return extracted_id > 0; })
//     );
//
//     CustomUserRecord empty_record{0, false};
//     CustomUserRecord bad_record{-5, true};
//     CustomUserRecord good_record{42, true};
//
//     // Missing data (is_id_set = false) -> FAILS (required)
//     EXPECT_FALSE(f.ValidateIn(empty_record));
//
//     // Present but invalid (< 0) -> FAILS
//     EXPECT_FALSE(f.ValidateIn(bad_record));
//
//     // Present and valid (> 0) -> PASSES
//     EXPECT_TRUE(f.ValidateIn(good_record));
// }
