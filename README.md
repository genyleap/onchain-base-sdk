# onchain-base-sdk

A native, reusable C++26 SDK for EVM applications, with Base as its first qualified network. The core is framework-independent; Qt, networking providers, and signers are opt-in boundaries.

**Development status:** initial engineering baseline; no production release yet.

- [Requirements](docs/REQUIREMENTS.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Decisions](docs/adr/0001-baseline.md)
- [Threat model](docs/THREAT_MODEL.md)
- [Roadmap and visual status](docs/ROADMAP.md)
- [Execution protocol](docs/EXECUTION_PROTOCOL.md)
- [Checkpoint](docs/EXECUTION_STATE.md)
- [Verification](docs/VERIFICATION.md)

The project is governed by [ai-for-modern-cpp](https://github.com/thecompez/ai-for-modern-cpp/tree/6f8e24ec1d88320402a7d39d8b9fef4a5063cdbf). Base is a supported chain, not an affiliation or official endorsement. The SDK does not hold funds or send transactions automatically.
