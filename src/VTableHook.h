#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>

#include "REL/Relocation.h"

namespace stle
{
	// Called once per slot during installation. An input thread can enter the thunk
	// inside safe_write, before VirtualProtect restores the page protection.
	template <class F>
	void write_vfunc(std::uintptr_t a_table, std::size_t a_index, F a_thunk, std::atomic<F>& a_original)
	{
		const auto slot = a_table + sizeof(std::uintptr_t) * a_index;
		const auto original = *reinterpret_cast<const std::uintptr_t*>(slot);
		a_original.store(reinterpret_cast<F>(original), std::memory_order_release);
		REL::safe_write(slot, reinterpret_cast<std::uintptr_t>(a_thunk));
	}
}
