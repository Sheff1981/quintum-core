#pragma once
#include "crypto/secp256k1.hpp"
#include "crypto/ml_dsa.hpp"

namespace quintum::crypto {

// Experimental suite. The caller must supply a domain-separated digest
// binding the transaction, network, suite and both public keys.
// Not a consensus script or an activation mechanism.
enum class HybridResult {
    valid,
    invalid_classical,
    invalid_post_quantum,
    malformed,
    backend_unavailable,
};

[[nodiscard]] inline HybridResult verify_hybrid(
    const Hash256& digest,
    const PublicKey& classical_key,
    const CompactSignature& classical_signature,
    std::span<const Byte> pq_key,
    std::span<const Byte> pq_signature) noexcept
{
    if (pq_key.size() != ml_dsa65::public_key_bytes ||
        pq_signature.size() != ml_dsa65::signature_bytes)
        return HybridResult::malformed;
    if (!verify_ecdsa(digest, classical_signature, classical_key))
        return HybridResult::invalid_classical;
    constexpr std::array<Byte, 17> context{
        'Q','U','I','N','T','U','M','-','H','Y','B','R','I','D','-','V','1'};
    switch (ml_dsa65::verify(pq_key, digest, pq_signature, context)) {
    case ml_dsa65::VerifyResult::valid: return HybridResult::valid;
    case ml_dsa65::VerifyResult::invalid: return HybridResult::invalid_post_quantum;
    case ml_dsa65::VerifyResult::malformed: return HybridResult::malformed;
    case ml_dsa65::VerifyResult::backend_unavailable: return HybridResult::backend_unavailable;
    }
    return HybridResult::invalid_post_quantum;
}

} // namespace quintum::crypto
