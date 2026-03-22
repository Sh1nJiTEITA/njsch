#include <gtest/gtest.h>
#include <string>
#include "validator.h"


using namespace nj::sch;

// Define a dummy enum to use as Tags for our tests
enum class TestTag {
    Integer = 1,
    String = 2,
    Float = 3
};

// ============================================================================
// TEST SUITE 1: Individual Validator Nodes
// ============================================================================
TEST(ValidatorNodeTest, SingleLambdaValidation) {
    auto v = Validator<TestTag::Integer>(
        [](int x) { return x > 0; }
    );

    EXPECT_TRUE(v(5));
    EXPECT_FALSE(v(-5));
}

TEST(ValidatorNodeTest, ChainedLambdaValidation) {
    // Chained validators act as an AND statement. All must return true.
    auto v = Validator<TestTag::String>(
        [](const std::string& s) { return !s.empty(); },
        [](const std::string& s) { return s.length() >= 3; },
        [](const std::string& s) { return s[0] == 'A'; }
    );

    EXPECT_TRUE(v("Apple"));
    EXPECT_FALSE(v("Ap"));    // Fails length check
    EXPECT_FALSE(v("Banana"));// Fails starting character check
    EXPECT_FALSE(v(""));      // Fails empty check
}

// Dummy function for testing pointers
bool IsEven(int x) { return x % 2 == 0; }

TEST(ValidatorNodeTest, NullPointerSafety) {
    bool (*null_func)(int) = nullptr;

    // The framework should safely skip null_func and only evaluate IsEven
    auto v = Validator<TestTag::Integer>(null_func, IsEven);

    EXPECT_TRUE(v(4));  // Valid and even
    EXPECT_FALSE(v(5)); // Valid but odd
}

TEST(ValidatorNodeTest, BooleanConversion) {
    auto v_empty = Validator<TestTag::Integer>();
    auto v_filled = Validator<TestTag::Integer>([](int){ return true; });

    // Node casted to bool should equal the size of its validate_chain
    EXPECT_FALSE(static_cast<bool>(v_empty));
    EXPECT_TRUE(static_cast<bool>(v_filled));
}

// ============================================================================
// TEST SUITE 2: Validator Composition
// ============================================================================

TEST(ValidatorCompositionTest, CompositionCreationAndTags) {
    auto comp = Validator(
        Validator<TestTag::Integer>([](int x) { return x == 1; }),
        Validator<TestTag::String>([](const std::string& s) { return s == "test"; })
    );

    EXPECT_EQ(comp.node_size, 2);

    auto tags = comp.Tags();
    ASSERT_EQ(tags.size(), 2);
    EXPECT_EQ(tags[0], TestTag::Integer);
    EXPECT_EQ(tags[1], TestTag::String);
}

TEST(ValidatorCompositionTest, DirectTagValidation) {
    auto comp = Validator(
        Validator<TestTag::Integer>([](int x) { return x == 1; }),
        Validator<TestTag::String>([](const std::string& s) { return s == "test"; })
    );

    // Validate using the explicit Tag
    EXPECT_TRUE(comp.Validate<TestTag::Integer>(1));
    EXPECT_FALSE(comp.Validate<TestTag::Integer>(2));

    EXPECT_TRUE(comp.Validate<TestTag::String>(std::string("test")));
    EXPECT_FALSE(comp.Validate<TestTag::String>(std::string("wrong")));
}

TEST(ValidatorCompositionTest, IndexSpecificValidation) {
    auto comp = Validator(
        Validator<TestTag::Integer>(
            [](int x) { return x > 0; },  // Index 0
            [](int x) { return x < 10; }  // Index 1
        )
    );

    // Test specific functions in the chain directly
    EXPECT_TRUE((comp.Validate<TestTag::Integer, 0>(5)));  // > 0
    EXPECT_FALSE((comp.Validate<TestTag::Integer, 0>(-1))); // !> 0

    EXPECT_TRUE((comp.Validate<TestTag::Integer, 1>(5)));   // < 10
    EXPECT_FALSE((comp.Validate<TestTag::Integer, 1>(15))); // !< 10
}

// ============================================================================
// TEST SUITE 3: Dynamic Validation & Tag Routing
// ============================================================================

// A dummy object to represent something we want to validate at runtime (like JSON)
struct MockDataObject {
    TestTag type;
    int int_val = 0;
    std::string str_val = "";
};

TEST(ValidatorRoutingTest, TagChoiceValidation) {
    auto comp = Validator(
        Validator<TestTag::Integer>([](const MockDataObject& obj) { return obj.int_val > 0; }),
        Validator<TestTag::String>([](const MockDataObject& obj) { return !obj.str_val.empty(); })
    );

    // This choice function acts as the bridge between runtime data and compile-time tags
    auto choice_func = [](const MockDataObject& obj, TestTag tag) {
        return obj.type == tag;
    };

    MockDataObject valid_int{TestTag::Integer, 42, ""};
    MockDataObject invalid_int{TestTag::Integer, -5, ""};
    
    MockDataObject valid_str{TestTag::String, 0, "hello"};
    MockDataObject invalid_str{TestTag::String, 0, ""};

    // The router should successfully map the object to the correct validator node
    EXPECT_TRUE(comp.Validate(valid_int, choice_func));
    EXPECT_FALSE(comp.Validate(invalid_int, choice_func));

    EXPECT_TRUE(comp.Validate(valid_str, choice_func));
    EXPECT_FALSE(comp.Validate(invalid_str, choice_func));
}

TEST(ValidatorRoutingTest, TagChoiceValidationStrictRouting) {
    // 1. Setup execution counters
    int int_invoke_count = 0;
    int str_invoke_count = 0;

    auto comp = Validator(
        Validator<TestTag::Integer>([&](const MockDataObject& obj) { 
            int_invoke_count++; // Track execution
            return obj.int_val > 0; 
        }),
        Validator<TestTag::String>([&](const MockDataObject& obj) { 
            str_invoke_count++; // Track execution
            return !obj.str_val.empty(); 
        })
    );

    auto choice_func = [](const MockDataObject& obj, TestTag tag) {
        return obj.type == tag;
    };

    // --- SCENARIO A: Valid Integer ---
    MockDataObject valid_int{TestTag::Integer, 42, ""};
    EXPECT_TRUE(comp.Validate(valid_int, choice_func));
    
    // Prove ONLY the integer validator ran
    EXPECT_EQ(int_invoke_count, 1);
    EXPECT_EQ(str_invoke_count, 0);

    // Reset counters for next run
    int_invoke_count = 0;
    str_invoke_count = 0;

    // --- SCENARIO B: Invalid Integer ---
    // (Crucial test: If the integer validation fails, does it accidentally 
    // bleed over and try the string validation?)
    MockDataObject invalid_int{TestTag::Integer, -5, ""};
    EXPECT_FALSE(comp.Validate(invalid_int, choice_func));
    
    // Prove it failed exactly where it was supposed to and immediately stopped
    EXPECT_EQ(int_invoke_count, 1);
    EXPECT_EQ(str_invoke_count, 0);

    // Reset counters
    int_invoke_count = 0;
    str_invoke_count = 0;

    // --- SCENARIO C: Valid String ---
    MockDataObject valid_str{TestTag::String, 0, "hello"};
    EXPECT_TRUE(comp.Validate(valid_str, choice_func));
    
    // Prove it completely skipped the integer validator and only ran the string one
    EXPECT_EQ(int_invoke_count, 0);
    EXPECT_EQ(str_invoke_count, 1);
}

// ============================================================================
// TEST SUITE 4: Compile-Time Merging (Operator |)
// ============================================================================

TEST(ValidatorMergeTest, OperatorBitwiseOr) {
    auto int_comp = Validator(
        Validator<TestTag::Integer>([](int x) { return x == 100; })
    );

    auto str_comp = Validator(
        Validator<TestTag::String>([](std::string s) { return s == "Merged"; })
    );

    // Merge the two compositions!
    auto merged_comp = int_comp | str_comp;

    EXPECT_EQ(merged_comp.node_size, 2);
    
    // Both validations should now work on the single merged object
    EXPECT_TRUE(merged_comp.Validate<TestTag::Integer>(100));
    EXPECT_FALSE(merged_comp.Validate<TestTag::Integer>(99));

    EXPECT_TRUE(merged_comp.Validate<TestTag::String>(std::string("Merged")));
    EXPECT_FALSE(merged_comp.Validate<TestTag::String>(std::string("Fail")));
}
