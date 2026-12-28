#pragma once
#include "crypto/hybrid_transcript.hpp"
#include "primitives/transaction.hpp"

namespace quintum::crypto {

// Experimental only: previous_output must come from the trusted UTXO view.
[[nodiscard]] inline std::optional<Hash256> hybrid_transaction_digest(
    const Hash256& genesis, const Transaction& tx, std::uint32_t input_index,
    const TxOutput& previous_output, const PublicKey& classical_key,
    const ml_dsa65::PublicKey& pq_key)
{
    if (input_index >= tx.inputs.size() || tx.is_coinbase() ||
        validate_transaction_structure(tx) != TxStructureError::none)
        return std::nullopt;

    Transaction unsigned_tx = tx;
    for (auto& input : unsigned_tx.inputs)
        input.unlocking_script.clear();
    const auto tx_commitment = sha256(serialize_transaction(unsigned_tx));

    const auto& outpoint = tx.inputs[input_index].previous_output;
    Bytes spent;
    spent.insert(spent.end(), outpoint.txid.begin(), outpoint.txid.end());
    append_little_endian(spent, outpoint.index);
    append_little_endian(spent, previous_output.value);
    append_compact_size(spent, previous_output.locking_script.size());
    spent.insert(spent.end(), previous_output.locking_script.begin(),
        previous_output.locking_script.end());
    return hybrid_digest(genesis, tx_commitment, input_index, sha256(spent),
        classical_key, pq_key);
}

} // namespace quintum::crypto
