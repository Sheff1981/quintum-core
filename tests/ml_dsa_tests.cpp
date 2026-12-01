#include "crypto/ml_dsa.hpp"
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
