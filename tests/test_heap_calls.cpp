// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file test_heap_calls.cpp
 * @brief The test program's own operator new, which counts its calls, so that a test can prove that
 * the driver makes none.
 *
 * In a file of its own: where GCC 14 inlines only one of the two operators at a call, it reports
 * them as mismatched.
 */
#include <cstddef>
#include <cstdlib>
#include <new>

#include "mock_ntc_thermistor.hpp"

std::size_t& ntc_thermistor_test::HeapCalls() noexcept {
  static std::size_t calls = 0;
  return calls;
}

void* operator new(std::size_t size) {
  ++ntc_thermistor_test::HeapCalls();
  // NOLINTNEXTLINE(cppcoreguidelines-no-malloc,cppcoreguidelines-owning-memory)
  void* memory = std::malloc((size > 0U) ? size : 1U);
  if (memory == nullptr) {
    std::abort();
  }
  return memory;
}
void operator delete(void* memory) noexcept {
  std::free(memory); // NOLINT(cppcoreguidelines-no-malloc,cppcoreguidelines-owning-memory)
}
void operator delete(void* memory, std::size_t size) noexcept {
  (void)size;
  std::free(memory); // NOLINT(cppcoreguidelines-no-malloc,cppcoreguidelines-owning-memory)
}
