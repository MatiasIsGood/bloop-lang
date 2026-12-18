#include "tests/vm/defs.hpp"

#include <limits>
#include <string>

#define PREFIX "integers"

TEST_CASE("integers are 64-bit everywhere") {
    static_assert(sizeof(bloop::BloopInt) == 8 && sizeof(bloop::BloopUInt) == 8);
    bloop::test::CheckArray(MAKE_RELATIVE_PATH(PREFIX, "beyond_32_bits"), Value::Type::t_int,
        std::array<bloop::BloopInt, 4>{ 2147483648ll, 10000000000ll, -2147483649ll, 4294967296ll });
}

// the documented behavior, which has to come from the VM rather than the C++ compiler: signed overflow is
// undefined behavior in C++, as is converting a double that doesn't fit in an int
TEST_CASE("int arithmetic wraps around") {
    auto ret = bloop::test::TEST_ExecuteBuffer("let a = 9223372036854775807; return a + 1;");
    REQUIRE(ret.has_value());
    REQUIRE(ret->i == std::numeric_limits<bloop::BloopInt>::min());

    ret = bloop::test::TEST_ExecuteBuffer("let a = -9223372036854775807 - 1; return a - 1;");
    REQUIRE(ret.has_value());
    REQUIRE(ret->i == std::numeric_limits<bloop::BloopInt>::max());

    ret = bloop::test::TEST_ExecuteBuffer("let a = 9223372036854775807; return a * 2;");
    REQUIRE(ret.has_value());
    REQUIRE(ret->i == -2);

    ret = bloop::test::TEST_ExecuteBuffer("let a = -9223372036854775807 - 1; return -a;");
    REQUIRE(ret.has_value());
    REQUIRE(ret->i == std::numeric_limits<bloop::BloopInt>::min());

    ret = bloop::test::TEST_ExecuteBuffer("let a = 9223372036854775807; a++; return a;");
    REQUIRE(ret.has_value());
    REQUIRE(ret->i == std::numeric_limits<bloop::BloopInt>::min());

    ret = bloop::test::TEST_ExecuteBuffer("let a = -9223372036854775807 - 1; a--; return a;");
    REQUIRE(ret.has_value());
    REQUIRE(ret->i == std::numeric_limits<bloop::BloopInt>::max());
}
TEST_CASE("doubles that don't fit in an int as an index") {
    // they saturate, so they're out of bounds like any other huge index
    for (const auto src : { "let a = [1]; return a[1e300];", "let a = [1]; return a[-1e300];", "return \"abc\"[1e300];" }) {
        INFO(src);
        const auto ret = bloop::test::TEST_ExecuteBuffer(src);
        REQUIRE(ret.has_value());
        REQUIRE(ret->type == Value::Type::t_undefined);
        REQUIRE(bloop::test::TEST_LastOutput().find("out of bounds index") != std::string::npos);
    }

    // NaN isn't any index (and converting it to an int is undefined behavior in C++)
    const auto ret = bloop::test::TEST_ExecuteBuffer("let a = [1]; return a[0.0 / 0.0];");
    REQUIRE(ret.has_value());
    REQUIRE(ret->type == Value::Type::t_undefined);
    REQUIRE(bloop::test::TEST_LastOutput().find("NaN can't be converted to an integer") != std::string::npos);
}
