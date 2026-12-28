#pragma once
#include "crypto/hybrid_auth.hpp"
#include "crypto/sha256.hpp"
#include <algorithm>
#include <cstdint>

namespace quintum::crypto {

// Experimental transcript v1. transaction_commitment must commit to all
// transaction fields except authorization data, and previous_output_commitment
// must commit to the referenced outpoint, amount and locking script.
[[nodiscard]] inline Hash256 hybrid_digest(
    const Hash256& genesis,
    const Hash256& transaction_commitment,
    std::uint32_t input_index,
    const Hash256& previous_output_commitment,
    const PublicKey& classical_key,
    const ml_dsa65::PublicKey& pq_key)
{
    constexpr std::array<Byte, 21> domain{
        'Q','U','I','N','T','U','M','-','H','Y','B','R','I','D','-','T','X','-','V','1',0};
    std::array<Byte, domain.size() + 32U * 3U + 4U + 33U +
        ml_dsa65::public_key_bytes> bytes{};
    auto out = bytes.begin();
    out = std::copy(domain.begin(), domain.end(), out);
    out = std::copy(genesis.begin(), genesis.end(), out);
    out = std::copy(transaction_commitment.begin(), transaction_commitment.end(), out);
    for (unsigned i = 0; i < 4U; ++i)
        *out++ = static_cast<Byte>(input_index >> (8U * i));
    out = std::copy(previous_output_commitment.begin(), previous_output_commitment.end(), out);
    out = std::copy(classical_key.begin(), classical_key.end(), out);
    std::copy(pq_key.begin(), pq_key.end(), out);
    return sha256(bytes);
}

} // namespace quintum::crypto
