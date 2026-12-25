#include "benchmark/engine_info.hpp"

namespace opentrace {

std::uint32_t engine_abi_version() noexcept {
  return 1U;
}

long cpp_standard_version() noexcept {
  return __cplusplus;
}

}  // namespace opentrace
