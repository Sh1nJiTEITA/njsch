#include "field.h"
#include "schema.h"
#include "validator.h"
#include <gtest/gtest.h>
#include <string>
#include <unordered_map>

using namespace nj::sch;

// ============================================================================
// SETUP MOCKS
// ============================================================================

enum class FieldTag { IntVal, StringVal };

struct MockValue {
    int int_val = 0;
    std::string str_val = "";
};

using MockJsonObject = std::unordered_map<std::string, MockValue>;

// ============================================================================
// SCHEMA TESTS
// ============================================================================

//! @brief Tests that a Schema correctly validates a complete and valid object.
//! @details Verifies that when all required fields are present and satisfy
//! their validators, Schema::Validate returns true.
TEST(SchemaTest, ValidFullObject) {
    auto schema = Schema(
        Field("id", true, Validator<FieldTag::IntVal>([](const MockValue& v) {
                  return v.int_val > 0;
              })),
        Field(
            "name", true,
            Validator<FieldTag::StringVal>([](const MockValue& s) {
                return !s.str_val.empty();
            })
        )
    );

    MockJsonObject user;
    user["id"] = {42, ""};
    user["name"] = {0, "Gemini"};

    EXPECT_TRUE(schema.Validate(user));
    // Test the operator() overload as well
    // EXPECT_TRUE(schema(user));
}

//! @brief Tests Schema failure when a REQUIRED field is missing.
//! @details In a Schema, the overall validation is a logical AND of all fields.
//! If one required field is missing, the entire Schema must fail.
// TEST(SchemaTest, MissingRequiredField) {
//     auto schema = detail::Schema(
//         Field("id", true, Validator<FieldTag::IntVal>([](int v) { return v >
//         0; })), Field("optional_tag", false,
//         Validator<FieldTag::StringVal>([](auto) { return true; }))
//     );
//
//     MockJsonObject user;
//     // "id" is missing, only optional_tag is present
//     user["optional_tag"] = {0, "beta"};
//
//     EXPECT_FALSE(schema.Validate(user));
// }
//
// //! @brief Tests Schema failure when field values do not satisfy validators.
// //! @details Even if all keys are present, if a single validator returns
// false,
// //! the entire Schema validation must result in false.
// TEST(SchemaTest, InvalidFieldValue) {
//     auto schema = detail::Schema(
//         Field("age", true, Validator<FieldTag::IntVal>([](int v) { return v
//         >= 18; }))
//     );
//
//     MockJsonObject user;
//     user["age"] = {16, ""}; // Fails validator ( < 18 )
//
//     EXPECT_FALSE(schema.Validate(user));
// }
//
// //! @brief Tests Schema with mixed required and optional fields.
// //! @details Verifies that optional fields do not cause failure when missing,
// //! but still apply validation logic if they ARE present.
// TEST(SchemaTest, MixedOptionalLogic) {
//     auto schema = detail::Schema(
//         Field("id", true, Validator<FieldTag::IntVal>([](int v) { return v >
//         0; })), Field("email", false, Validator<FieldTag::StringVal>([](const
//         std::string& s) { return s.find('@') != std::string::npos; }))
//     );
//
//     MockJsonObject user;
//     user["id"] = {101, ""};
//
//     // SCENARIO 1: Optional field missing -> Should Pass
//     EXPECT_TRUE(schema.Validate(user));
//
//     // SCENARIO 2: Optional field present but invalid -> Should Fail
//     user["email"] = {0, "invalid_email_handle"};
//     EXPECT_FALSE(schema.Validate(user));
//
//     // SCENARIO 3: Optional field present and valid -> Should Pass
//     user["email"] = {0, "test@example.com"};
//     EXPECT_TRUE(schema.Validate(user));
// }
//
// //! @brief Tests an empty Schema.
// //! @details An empty schema contains no constraints; therefore, by the logic
// //! of a fold expression (unary left fold over an empty pack for && is true),
// //! it should validate any input.
// TEST(SchemaTest, EmptySchema) {
//     detail::Schema<> empty_schema;
//     MockJsonObject user;
//
//     EXPECT_TRUE(empty_schema.Validate(user));
// }
