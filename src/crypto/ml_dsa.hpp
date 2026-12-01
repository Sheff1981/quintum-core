#pragma once

#include "core/types.hpp"

#include <array>
#include <cstddef>
#include <span>

namespace quintum::crypto::ml_dsa65 {

// FIPS 204 parameter set. Experimental interface; not consensus-enabled.
inline constexpr std::size_t public_key_bytes = 1952U;
inline constexpr std::size_t secret_key_bytes = 4032U;
inline constexpr std::size_t signature_bytes = 3309U;
inline constexpr std::size_t max_context_bytes = 255U;

using PublicKey = std::array<Byte, public_key_bytes>;
using Signature = std::array<Byte, signature_bytes>;

enum class VerifyResult {
    valid,
    invalid,
    malformed,
    backend_unavailable,
};

// Until a reviewed backend is integrated, verification must fail closed.
// Never treat backend_unavailable as successful authorization.
[[nodiscard]] inline VerifyResult verify(
    std::span<const Byte> public_key,
    std::span<const Byte> message,
    std::span<const Byte> signature,
    std::span<const Byte> context = {}) noexcept
{
    (void)message;
    if (public_key.size() != public_key_bytes ||
        signature.size() != signature_bytes ||
        context.size() > max_context_bytes) {
        return VerifyResult::malformed;
    }
    return VerifyResult::backend_unavailable;
}

} // namespace quintum::crypto::ml_dsa65
