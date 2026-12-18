#pragma once

#include <cstdint>

#if defined(_MSC_VER)
#include <intrin.h>
#endif

namespace bloop {

	// where the C++ stack is right now (the frame, not a local: sanitizers can move locals off the stack)
	[[nodiscard]] inline std::uintptr_t NativeStackAddress() noexcept {
#if defined(_MSC_VER)
		return reinterpret_cast<std::uintptr_t>(_AddressOfReturnAddress());
#else
		return reinterpret_cast<std::uintptr_t>(__builtin_frame_address(0));
#endif
	}

	// how much of the stack has been used since `base` (an earlier NativeStackAddress() on the same thread).
	// the stack grows down on every platform bloop runs on
	[[nodiscard]] inline std::uintptr_t NativeStackUsedSince(std::uintptr_t base) noexcept {
		const auto here = NativeStackAddress();
		return here < base ? base - here : 0u;
	}
}
