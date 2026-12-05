#include "tests/vm/defs.hpp"

#include <stdexcept>

// a comma right before the closing bracket of an array literal is allowed, as in an object literal

TEST_CASE("array literal with a trailing comma") {
    const auto ret = bloop::test::TEST_ExecuteBuffer(BLOOPTEXT("return [1, 2, 3,];"));
    REQUIRE(ret.has_value());
    REQUIRE(ret->IsArray());
    REQUIRE(ret->obj->array.count == 3);
    REQUIRE(ret->obj->array.values[2].i == 3);
}
TEST_CASE("array literal with one element and a trailing comma") {
    const auto ret = bloop::test::TEST_ExecuteBuffer(BLOOPTEXT("return [7,];"));
    REQUIRE(ret.has_value());
    REQUIRE(ret->IsArray());
    REQUIRE(ret->obj->array.count == 1);
    REQUIRE(ret->obj->array.values[0].i == 7);
}
TEST_CASE("nested and multi-line array literals with trailing commas") {
    const auto ret = bloop::test::TEST_ExecuteBuffer(BLOOPTEXT(
        "const points = [\n"
        "    [0, 1,],\n"
        "    [2, 3],\n"
        "    { x: [4, 5,], },\n"
        "];\n"
        "return [std.length(points), points[0][1], points[2].x[1], std.length(points[0]),];"));
    REQUIRE(ret.has_value());
    REQUIRE(ret->IsArray());
    REQUIRE(ret->obj->array.count == 4);
    REQUIRE(ret->obj->array.values[0].i == 3);
    REQUIRE(ret->obj->array.values[1].i == 1);
    REQUIRE(ret->obj->array.values[2].i == 5);
    REQUIRE(ret->obj->array.values[3].i == 2);
}
TEST_CASE("an array literal still needs an element before a comma") {
    REQUIRE_THROWS(bloop::test::TEST_CompileBuffer(BLOOPTEXT("const a = [,];")));
    REQUIRE_THROWS(bloop::test::TEST_CompileBuffer(BLOOPTEXT("const a = [1,,];")));
    REQUIRE_THROWS(bloop::test::TEST_CompileBuffer(BLOOPTEXT("const a = [1, , 2];")));
}
TEST_CASE("other comma lists don't take a trailing comma") {
    REQUIRE_THROWS(bloop::test::TEST_CompileBuffer(BLOOPTEXT("fn f(a, b) { return a; }\nf(1, 2,);")));
    REQUIRE_THROWS(bloop::test::TEST_CompileBuffer(BLOOPTEXT("let a = 0;\na = 1,;")));
}
