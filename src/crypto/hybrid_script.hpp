#pragma once
#include "crypto/hybrid_transaction.hpp"

namespace quintum::crypto {

// Provisional version, intentionally not registered in consensus.
inline constexpr Byte hybrid_script_version = 0x04U;
inline constexpr std::size_t hybrid_lock_size = 1U + 33U + ml_dsa65::public_key_bytes;
inline constexpr std::size_t hybrid_unlock_size = 1U + 64U + ml_dsa65::signature_bytes;

[[nodiscard]] inline Bytes make_hybrid_lock(
    const PublicKey& classical, const ml_dsa65::PublicKey& pq)
{
    if (!is_valid_public_key(classical)) return {};
    Bytes out{hybrid_script_version};
    out.insert(out.end(), classical.begin(), classical.end());
    out.insert(out.end(), pq.begin(), pq.end());
    return out;
}

[[nodiscard]] inline Bytes make_hybrid_unlock(
    const CompactSignature& classical, const ml_dsa65::Signature& pq)
{
    Bytes out{hybrid_script_version};
    out.insert(out.end(), classical.begin(), classical.end());
    out.insert(out.end(), pq.begin(), pq.end());
    return out;
}

[[nodiscard]] inline HybridResult verify_hybrid_input(
    const Hash256& genesis, const Transaction& tx, std::uint32_t index,
    const TxOutput& previous)
{
    if (index >= tx.inputs.size()) return HybridResult::malformed;
    const auto& lock = previous.locking_script;
    const auto& unlock = tx.inputs[index].unlocking_script;
    if (lock.size() != hybrid_lock_size || unlock.size() != hybrid_unlock_size ||
        lock.front() != hybrid_script_version || unlock.front() != hybrid_script_version)
        return HybridResult::malformed;
    PublicKey classical{};
    ml_dsa65::PublicKey pq{};
    CompactSignature signature{};
    std::copy_n(lock.begin() + 1, classical.size(), classical.begin());
    std::copy_n(lock.begin() + 34, pq.size(), pq.begin());
    std::copy_n(unlock.begin() + 1, signature.size(), signature.begin());
    const auto digest = hybrid_transaction_digest(genesis, tx, index, previous, classical, pq);
    if (!digest) return HybridResult::malformed;
    return verify_hybrid(*digest, classical, signature, pq,
        std::span<const Byte>{unlock}.subspan(65U));
}

} // namespace quintum::crypto
