# ADR-0056: Generate Strict Solidity ABI Return Decoders

- Status: Accepted for bounded development
- Date: 2026-12-12
- Scope: P04 extension to the Solidity ABI JSON generator

## Context

The initial ABI JSON generator emitted selectors and passive calldata preparation, but left output decoding to handwritten code. This duplicated schema knowledge and made the generated binding incomplete for ordinary read calls. The existing aggregate ABI decoder already provides strict canonical offsets, recursive scalar validation, UTF-8 validation, full input consumption and bounded node/byte budgets.

## Decision

For every ABI function, emit a `decodeResult_<function>` declaration and implementation accepting `std::span<const std::uint8_t>` and returning `std::expected<T, abi::Error>`.

- Zero outputs return `std::expected<void, abi::Error>` and accept only an empty byte sequence; unexpected bytes return `TrailingData`.
- One output returns the corresponding generated C++ type directly.
- Multiple outputs return an aggregate `Result_<function>` struct with sanitized, unique output field names.
- Tuple outputs use generated `Tuple_<function>_oN` structs. Nested tuples and fixed/dynamic arrays recurse through the same schema and extraction generators.
- Scalars include address, bool, signed/unsigned integers, fixed/dynamic bytes, string and function values. Fixed bytes and function values are projected into bounded `std::array` types; dynamic bytes and strings retain owning values.
- The generated decoder builds the output tuple schema and calls `aggregate::decode`. Extraction moves owned scalar/array/tuple values from the decoded Node tree into the typed result rather than copying the entire tree again.

The existing schema-node limit applies independently to input and output schemas. The aggregate decoder remains authoritative for canonical offsets, array cardinality, UTF-8, total encoded size and expanded value-node limits. No RPC request, `eth_call`, transport, signing or transaction submission is generated.

## Alternatives

- Generate handwritten scalar and array decoders independently of the aggregate codec: rejected because it duplicates canonical offset and resource-limit logic.
- Return an untyped `aggregate::Node` tree to every caller: rejected because it leaks schema internals and requires repeated manual projection.
- Use a generic tuple-of-variant output: rejected in favor of stable named structs for multiple outputs and typed values for single outputs.

## Consequences

Generated bindings now cover both passive call preparation and strict raw ABI result decoding. Existing handwritten token modules remain independent and are not migrated automatically. Event/error/constructor bindings, payable value transfer and network orchestration remain out of scope. ADR-0054's initial deferral of output decoding is superseded by this decision.

## Verification

Generated-module tests cover bool, signed integer, fixed bytes, function, dynamic bytes, string, uint256 array, tuple, array-of-tuples and multiple-output struct projections. Empty-output strictness, truncated scalar data, trailing bytes, input/output schema-node limits and unsupported output types are tested. The installed consumer compiles and executes the same generated result decoders from the installed package.

References: [Solidity ABI specification](https://docs.soliditylang.org/en/latest/abi-spec.html), [ADR-0054](0054-solidity-abi-json-codegen.md).
