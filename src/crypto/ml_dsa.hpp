#pragma once

#include "core/types.hpp"

#include <array>
#include <cstddef>
#include <span>
#ifdef QUINTUM_ENABLE_ML_DSA
#include <oqs/oqs.h>
#include <memory>
#endif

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
#ifdef QUINTUM_ENABLE_ML_DSA
    const std::unique_ptr<OQS_SIG, decltype(&OQS_SIG_free)> backend(
        OQS_SIG_new(OQS_SIG_alg_ml_dsa_65), &OQS_SIG_free);
    if (!backend || backend->length_public_key != public_key_bytes ||
        backend->length_signature != signature_bytes) {
        return VerifyResult::backend_unavailable;
    }
    return OQS_SIG_verify_with_ctx_str(
        backend.get(), message.data(), message.size(),
        signature.data(), signature.size(), context.data(), context.size(),
        public_key.data()) == OQS_SUCCESS
        ? VerifyResult::valid : VerifyResult::invalid;
#else
    return VerifyResult::backend_unavailable;
#endif
}

#ifdef QUINTUM_ENABLE_ML_DSA
// Caller owns secret storage and must securely erase it after use.
[[nodiscard]] inline bool generate_keypair(
    std::span<Byte> public_key, std::span<Byte> secret_key) noexcept
{
    if (public_key.size() != public_key_bytes ||
        secret_key.size() != secret_key_bytes) return false;
    const std::unique_ptr<OQS_SIG, decltype(&OQS_SIG_free)> backend(
        OQS_SIG_new(OQS_SIG_alg_ml_dsa_65), &OQS_SIG_free);
    if (!backend || backend->length_public_key != public_key_bytes ||
        backend->length_secret_key != secret_key_bytes) return false;
    if (OQS_SIG_keypair(backend.get(), public_key.data(), secret_key.data()) == OQS_SUCCESS)
        return true;
    OQS_MEM_cleanse(secret_key.data(), secret_key.size());
    return false;
}

[[nodiscard]] inline bool sign(
    std::span<const Byte> secret_key, std::span<const Byte> message,
    std::span<Byte> signature, std::span<const Byte> context = {}) noexcept
{
    if (secret_key.size() != secret_key_bytes ||
        signature.size() != signature_bytes ||
        context.size() > max_context_bytes) return false;
    const std::unique_ptr<OQS_SIG, decltype(&OQS_SIG_free)> backend(
        OQS_SIG_new(OQS_SIG_alg_ml_dsa_65), &OQS_SIG_free);
    if (!backend || backend->length_secret_key != secret_key_bytes ||
        backend->length_signature != signature_bytes) return false;
    std::size_t written = 0;
    return OQS_SIG_sign_with_ctx_str(
        backend.get(), signature.data(), &written,
        message.data(), message.size(), context.data(), context.size(),
        secret_key.data()) == OQS_SUCCESS && written == signature_bytes;
}
#endif

} // namespace quintum::crypto::ml_dsa65
