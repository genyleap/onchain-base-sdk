# ADR-0157: Explicit ENSIP-19 standalone reverse registrar reads

- Date: 2026-12-14
- Base: 162e6e6
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented and targeted local verification passed; independent deployment and composed acquisition remain open.

## Reference and decision

ENSIP-19 (https://docs.ens.domains/ensip/19/) distinguishes registry-independent chain-specific registrars from the registry-based reverse path. The ENS reverse registrar reference (https://docs.ens.domains/registry/reverse/) recommends against hardcoding deployment addresses. ENSv1 L2ReverseRegistrar exposes nameForAddr(address) returning string; the ENS frontend reference (https://github.com/ensdomains/frontend-template/blob/main/src/hooks/useEnsNameOptimistic.tsx) confirms the ABI. This is not the pinned Base Basenames ReverseRegistrar.sol of ADR-0106. Neither current deployed bytecode nor an authoritative registrar discovery result has been qualified. The existing native registry path remains available.

Add getRegistrarName to BasenamesResolver for an explicitly selected nonzero registrar and nonzero account on Base or Base Sepolia. Offline pinned Cast (ADR-0106 image) reproduced selector 0x4ec3bd23. Reuse ABI address encoding, call binding and bounded string decoding. No hardcoded deployment, write or implicit fallback. Add RegistrarNameSession and a dedicated account-keyed RegistrarNameObservation in BasenamesResolverRpc. Reuse ReadSession's private string-decoding path for chain check, EIP-1898 canonical block call and final height/hash recheck, with an internal node placeholder never exposed in the account-keyed result. Keep previous public ReadSession/Observation layouts and method enum unchanged. Borrow client exclusively; serialize advancement/completion and drain accepted I/O after destruction. No retries, background worker or new dependency.

Add confirmRegistrarPrimaryName with explicit caller-selected registrar and native forward registry. Compare the same chain, account, block and full prepared calldata before reusing the existing forward record correlation helper and canonical name policy. Result retains registrar provenance alongside PrimaryName. This only confirms same-provider, same-block native forward observations for names supported by the selected profile; it is not full Universal Resolver/CCIP-read or arbitrary multichain ENS resolution. A direct reverse record alone is not an authenticated identity. Existing registry-based confirmation uses the same extracted forward checks; no public layout changes or new module edges.

## Verification scope

Consolidated targeted Clang RPC build, legacy resolver/confirmation regressions and new passive calldata, account-keyed read, absence, invalid reply, changed block, destruction, all three name profiles, wrong account/calldata/chain/address checks. Pinned format/layout and diff checks, lexical and actual graph checks. No real deployment, full ENSIP-15 provider, automatic three-read composition, credentialed service, full SDK regression, non-Linux or new sanitizer claim until separately established. Record actual outcomes in VERIFICATION.md before accepting any gate.
