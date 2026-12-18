#include "tests/vm/defs.hpp"

#include <string>

// source that used to crash the compiler: it has to be rejected with a compile error instead

using Catch::Matchers::ContainsSubstring;

namespace {
	std::string Repeat(const std::string& s, std::size_t n) {
		std::string out;
		out.reserve(s.size() * n);
		for (std::size_t i = 0; i < n; i++)
			out += s;
		return out;
	}
	std::string Join(const std::string& item, const std::string& sep, std::size_t n) {
		std::string out = item;
		for (std::size_t i = 1; i < n; i++)
			out += sep + item;
		return out;
	}
}

TEST_CASE("the source ends right after a binary operator") {
	for (const auto src : { "return 1u +", "let total = 0;\ntotal += ", "type= ", "return [1, 2] =", "let x = 1; x -=" })
		REQUIRE_THROWS_WITH(bloop::test::TEST_CompileBuffer(src), ContainsSubstring("unexpected end of buffer"));
}

TEST_CASE("a subscript without an index") {
	REQUIRE_THROWS_WITH(bloop::test::TEST_CompileBuffer("let log = [];\nstd.array.push(log, 1) [];"), ContainsSubstring("expected an index expression"));
	REQUIRE_THROWS_WITH(bloop::test::TEST_CompileBuffer("let a = [];\na[] = 1;"), ContainsSubstring("expected an index expression"));
	REQUIRE_THROWS_WITH(bloop::test::TEST_CompileBuffer("let a = [];\nreturn a[];"), ContainsSubstring("expected an index expression"));
	REQUIRE_THROWS_WITH(bloop::test::TEST_CompileBuffer("let a = [];\nreturn a["), ContainsSubstring("unexpected end of buffer"));
}

TEST_CASE("deeply nested code is a compile error, not a native stack overflow") {
	constexpr std::size_t deep = 20000;

	const std::string sources[] = {
		"return " + Repeat("(", deep) + "1" + Repeat(")", deep) + ";",
		"return " + Repeat("[", deep) + Repeat("]", deep) + ";",
		"return " + Repeat("{a:", deep) + "1" + Repeat("}", deep) + ";",
		"return " + Repeat("!", deep) + "true;",
		"return " + Repeat("- ", deep) + "1;",
		"return " + Join("1", " + ", deep) + ";",
		"return " + Repeat("true ? ", deep) + "1" + Repeat(" : 2", deep) + ";",
		"let a; " + Repeat("a = ", deep) + "1;",
		"let a = [1]; return a" + Repeat("[0]", deep) + ";",
		"let a = {}; return a" + Repeat(".b", deep) + ";",
		"fn f(x) { return x; } return " + Repeat("f(", deep) + "1" + Repeat(")", deep) + ";",
		"return " + Repeat("() => ", deep) + "1;",
		"return `" + Repeat("${`", deep) + "x" + Repeat("`}", deep) + "`;",
		Repeat("{", deep) + "let x = 1;" + Repeat("}", deep),
		Repeat("if (true) ", deep) + "{ let x = 1; }",
		Repeat("while (false) ", deep) + "{}",
		Repeat("fn f() { ", deep) + "return 1;" + Repeat(" }", deep),
	};

	for (const auto& src : sources) {
		INFO(src.substr(0, 40));
		REQUIRE_THROWS_WITH(bloop::test::TEST_CompileBuffer(src), ContainsSubstring("nested too deeply"));
	}
}

TEST_CASE("nesting below the limit still works") {
	// far deeper than real code nests, but low enough for the parser's stack budget in every build
	// (its frames are several times bigger in some, see MAX_PARSER_STACK_BYTES)
	constexpr std::size_t depth = 40;

	auto ret = bloop::test::TEST_ExecuteBuffer("return " + Repeat("(", depth) + "1" + Repeat(")", depth) + ";");
	REQUIRE(ret.has_value());
	REQUIRE(ret->i == 1);

	ret = bloop::test::TEST_ExecuteBuffer("let x = 0; " + Repeat("{ x = x + 1; ", depth) + Repeat("}", depth) + " return x;");
	REQUIRE(ret.has_value());
	REQUIRE(ret->i == static_cast<bloop::BloopInt>(depth));

	// an operator chain doesn't recurse in the parser: it can be long
	constexpr std::size_t chain = 200;
	ret = bloop::test::TEST_ExecuteBuffer("return " + Join("1", " + ", chain) + ";");
	REQUIRE(ret.has_value());
	REQUIRE(ret->i == static_cast<bloop::BloopInt>(chain));

	// an else if chain doesn't nest in the parser, so it has no such limit
	ret = bloop::test::TEST_ExecuteBuffer("let x = 1; " + Repeat("if (x == 0) { x = 2; } else ", 5000) + "{ x = 3; } return x;");
	REQUIRE(ret.has_value());
	REQUIRE(ret->i == 3);
}

TEST_CASE("constants with the same text but different types stay apart") {
	// the constant pool is looked up by type and text
	const auto ret = bloop::test::TEST_ExecuteBuffer("return [1, \"1\", 1.0, 1u, true, \"true\", 1, \"1\"];");
	REQUIRE(ret.has_value());
	REQUIRE(ret->IsArray());
	REQUIRE(ret->obj->array.count == 8);
	const auto* v = ret->obj->array.values;
	REQUIRE(v[0].type == Value::Type::t_int);
	REQUIRE(v[1].IsString());
	REQUIRE(v[2].type == Value::Type::t_double);
	REQUIRE(v[3].type == Value::Type::t_uint);
	REQUIRE(v[4].type == Value::Type::t_bool);
	REQUIRE(v[5].IsString());
	REQUIRE(v[6].type == Value::Type::t_int);
	REQUIRE(v[7].IsString());
}

TEST_CASE("many distinct constants and variables compile") {
	// (looking up constants and variables used to take time in proportion to how many there were)
	std::string src = "fn f() { ";
	for (int i = 0; i < 30000; i++)
		src += "let v" + std::to_string(i) + " = " + std::to_string(i) + "; ";
	src += "return v29999 + v0; } return f();";

	const auto ret = bloop::test::TEST_ExecuteBuffer(src);
	REQUIRE(ret.has_value());
	REQUIRE(ret->i == 29999);
}
