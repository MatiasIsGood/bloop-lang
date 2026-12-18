#pragma once

#include "utils/defs.hpp"

#include <cmath>
#include <limits>

// integer arithmetic and conversions with the behavior the language documents, which plain C++ leaves undefined

namespace bloop::arithmetic {

	// ints wrap around past the largest or smallest value. Signed overflow is undefined behavior in C++
	// (the optimizer may assume it never happens), so the math is done in unsigned and converted back
	[[nodiscard]] constexpr bloop::BloopInt WrapAdd(bloop::BloopInt a, bloop::BloopInt b) noexcept {
		return static_cast<bloop::BloopInt>(static_cast<bloop::BloopUInt>(a) + static_cast<bloop::BloopUInt>(b));
	}
	[[nodiscard]] constexpr bloop::BloopInt WrapSub(bloop::BloopInt a, bloop::BloopInt b) noexcept {
		return static_cast<bloop::BloopInt>(static_cast<bloop::BloopUInt>(a) - static_cast<bloop::BloopUInt>(b));
	}
	[[nodiscard]] constexpr bloop::BloopInt WrapMul(bloop::BloopInt a, bloop::BloopInt b) noexcept {
		return static_cast<bloop::BloopInt>(static_cast<bloop::BloopUInt>(a) * static_cast<bloop::BloopUInt>(b));
	}
	[[nodiscard]] constexpr bloop::BloopInt WrapNeg(bloop::BloopInt a) noexcept {
		return static_cast<bloop::BloopInt>(bloop::BloopUInt{} - static_cast<bloop::BloopUInt>(a));
	}

	// a double that doesn't fit (or NaN) makes static_cast undefined behavior, so these saturate:
	// NaN becomes 0 and a value past the range becomes the nearest end of it
	[[nodiscard]] inline bloop::BloopInt DoubleToInt(bloop::BloopDouble d) noexcept {
		using Limits = std::numeric_limits<bloop::BloopInt>;
		constexpr auto two63 = 9223372036854775808.0; // 2^63, exact as a double

		if (std::isnan(d))
			return 0;
		if (d >= two63)
			return Limits::max();
		if (d < -two63)
			return Limits::min();
		return static_cast<bloop::BloopInt>(d);
	}
	// negative values go through int and wrap, as an int converted to a uint does
	[[nodiscard]] inline bloop::BloopUInt DoubleToUInt(bloop::BloopDouble d) noexcept {
		constexpr auto two64 = 18446744073709551616.0; // 2^64, exact as a double

		if (std::isnan(d))
			return 0u;
		if (d >= two64)
			return std::numeric_limits<bloop::BloopUInt>::max();
		if (d < 0.0)
			return static_cast<bloop::BloopUInt>(DoubleToInt(d));
		return static_cast<bloop::BloopUInt>(d);
	}
}
