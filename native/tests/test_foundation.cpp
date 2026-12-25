#include "benchmark/engine_info.hpp"

#include <cassert>
#include <iostream>

int main() {
  assert(opentrace::engine_abi_version() == 1U);
  assert(opentrace::cpp_standard_version() >= 202002L);
  std::cout << "opentrace_native_tests: foundation checks passed (C++="
            << opentrace::cpp_standard_version() << ")\n";
  return 0;
}
