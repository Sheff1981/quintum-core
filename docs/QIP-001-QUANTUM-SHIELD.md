# QIP-001 — Quantum Shield Foundation

Status: Draft; no consensus activation or implementation implied.

## Cryptographic suite
Candidate: secp256k1 ECDSA AND FIPS 204 ML-DSA-65.
Both signatures must verify; no fallback to either algorithm alone.
ML-DSA-65 public key: 1952 bytes; signature: 3309 bytes; secret key: 4032 bytes.
Use a pinned, independently reviewed implementation and official known-answer tests.
Do not implement lattice primitives locally.

## Consensus integration
Existing script versions 0x00–0x03 remain unchanged.
A candidate hybrid script version 0x04 is provisional until repository-wide collision audit.
Use canonical fixed-size encodings and reject trailing bytes, unknown suites and malformed keys.
Specify domain-separated signing transcript binding network/genesis, suite, transaction, input index and previous output. Preserve legacy sighash behavior.
Do not enable creation or spending of hybrid outputs until activation semantics are specified and tested. Existing nodes may reject new spends: deployment compatibility must be established before choosing upgrade mechanism.
Activation must be evaluated against the candidate branch, including reorgs, not merely the active tip.
No user funds should be sent to experimental hybrid scripts.

## Resource budget
Current default block limit: 1,000,000 bytes; script limit: 10,000 bytes.
ML-DSA-65 key plus signature alone consumes 5261 bytes. Define exact encoding and verification-cost limits before activation. Benchmark on Windows, Linux and ARM64. Bound malformed-input work.

## Wallet and migration
Independent secure key generation; encrypted storage and tested backup/restore for both keys.
Legacy addresses remain spendable under existing rules. Migration requires valid legacy authorization before a cryptographically relevant quantum attacker can forge it. No administrative recovery or forced confiscation.
No genesis, monetary policy, RandomX or storage format changes in this QIP.

## Acceptance gates
Official vectors; invalid and noncanonical signatures; either signature missing or invalid; cross-network replay; mutated transaction and previous output; resource exhaustion; activation boundary and reorg; wallet backup and restore; two-node interoperability; sanitizer and platform CI.
First implement and test the crypto backend in isolation, then design consensus integration. Mainnet activation requires separate reviewed specification.
