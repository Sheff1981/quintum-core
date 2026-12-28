#include "crypto/ml_dsa.hpp"
#include "crypto/hybrid_script.hpp"
#include <cassert>

int main()
{
    using namespace quintum::crypto::ml_dsa65;
    PublicKey pk{};
    Signature sig{};
    const std::array<quintum::Byte, 3> message{1U, 2U, 3U};
    const std::array<quintum::Byte, 2> context{4U, 5U};
    assert(verify({}, message, sig) == VerifyResult::malformed);
    assert(verify(pk, message, {}) == VerifyResult::malformed);
#ifdef QUINTUM_ENABLE_ML_DSA
    std::array<quintum::Byte, secret_key_bytes> sk{};
    assert(generate_keypair(pk, sk));
    assert(sign(sk, message, sig, context));
    {
        using namespace quintum::crypto;
        PrivateKey classical_secret{};
        classical_secret.back() = 1U;
        const auto classical_key = derive_public_key(classical_secret);
        assert(classical_key);
        quintum::Hash256 genesis{}, tx{}, previous{};
        const auto digest = hybrid_digest(genesis, tx, 0U, previous, *classical_key, pk);
        const auto classical_sig = sign_ecdsa(digest, classical_secret);
        assert(classical_sig);
        constexpr std::array<quintum::Byte, 17> hybrid_context{
            'Q','U','I','N','T','U','M','-','H','Y','B','R','I','D','-','V','1'};
        Signature hybrid_sig{};
        assert(sign(sk, digest, hybrid_sig, hybrid_context));
        assert(verify_hybrid(digest, *classical_key, *classical_sig, pk, hybrid_sig)
            == HybridResult::valid);
        auto bad_classical = *classical_sig;
        bad_classical.fill(0U);
        assert(verify_hybrid(digest, *classical_key, bad_classical, pk, hybrid_sig)
            == HybridResult::invalid_classical);
        auto bad_pq = hybrid_sig;
        bad_pq[0] ^= 1U;
        assert(verify_hybrid(digest, *classical_key, *classical_sig, pk, bad_pq)
            == HybridResult::invalid_post_quantum);
        assert(verify_hybrid(digest, *classical_key, *classical_sig, pk, {})
            == HybridResult::malformed);
        genesis[0] = 1U;
        const auto other_network = hybrid_digest(genesis, tx, 0U, previous, *classical_key, pk);
        assert(other_network != digest);
        assert(verify_hybrid(other_network, *classical_key, *classical_sig, pk, hybrid_sig)
            == HybridResult::invalid_classical);
        genesis[0] = 0U;
        assert(hybrid_digest(genesis, tx, 1U, previous, *classical_key, pk) != digest);
        tx[0] = 1U;
        assert(hybrid_digest(genesis, tx, 0U, previous, *classical_key, pk) != digest);
        tx[0] = 0U;
        previous[0] = 1U;
        assert(hybrid_digest(genesis, tx, 0U, previous, *classical_key, pk) != digest);
        quintum::Transaction payment;
        quintum::TxInput input;
        input.previous_output.index = 0U;
        input.previous_output.txid[0] = 1U;
        payment.inputs.push_back(input);
        payment.outputs.push_back({90U, {1U}});
        const quintum::TxOutput spent{100U, make_hybrid_lock(*classical_key, pk)};
        const auto payment_digest = hybrid_transaction_digest(genesis, payment, 0U,
            spent, *classical_key, pk);
        assert(payment_digest);
        const auto payment_classical = sign_ecdsa(*payment_digest, classical_secret);
        assert(payment_classical);
        Signature payment_pq{};
        assert(sign(sk, *payment_digest, payment_pq, hybrid_context));
        payment.inputs[0].unlocking_script = make_hybrid_unlock(*payment_classical, payment_pq);
        assert(verify_hybrid_input(genesis, payment, 0U, spent) == HybridResult::valid);
        auto altered = payment;
        altered.outputs[0].value++;
        assert(verify_hybrid_input(genesis, altered, 0U, spent) != HybridResult::valid);
        auto altered_spent = spent;
        altered_spent.value++;
        assert(verify_hybrid_input(genesis, payment, 0U, altered_spent) != HybridResult::valid);
        altered = payment;
        altered.inputs[0].unlocking_script.push_back(0U);
        assert(verify_hybrid_input(genesis, altered, 0U, spent) == HybridResult::malformed);
        OQS_MEM_cleanse(classical_secret.data(), classical_secret.size());
    }
    OQS_MEM_cleanse(sk.data(), sk.size());
    assert(verify(pk, message, sig, context) == VerifyResult::valid);
    auto changed = message;
    changed[0] ^= 1U;
    assert(verify(pk, changed, sig, context) == VerifyResult::invalid);
    assert(verify(pk, message, sig) == VerifyResult::invalid);
    sig[0] ^= 1U;
    assert(verify(pk, message, sig, context) == VerifyResult::invalid);
#else
    assert(verify(pk, message, sig, context) == VerifyResult::backend_unavailable);
#endif
}
