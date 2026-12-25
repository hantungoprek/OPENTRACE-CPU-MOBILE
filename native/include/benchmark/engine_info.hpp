#pragma once

#include <cstdint>

namespace opentrace {

/// Returns the placeholder C ABI version for Phase 0 foundation checks.
std::uint32_t engine_abi_version() noexcept;

/// Returns the compiled C++ standard value (__cplusplus).
long cpp_standard_version() noexcept;

}  // namespace opentrace
