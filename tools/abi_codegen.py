#!/usr/bin/env python3
"""Generate bounded C++26 module bindings from Solidity ABI JSON.

The generator is a build-time developer tool. It has no SDK runtime dependency.
It emits passive calldata preparation only; it never emits RPC, signing or submission code.
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from collections import Counter
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any


MAX_ABI_BYTES = 4 * 1024 * 1024
MAX_FUNCTIONS = 1024
MAX_PARAMETERS = 256
MAX_DEPTH = 32
MAX_ARRAY_COUNT = 4096
MAX_SCHEMA_NODES = 4096

CPP_KEYWORDS = set(
    """
    alignas alignof and and_eq asm atomic_cancel atomic_commit atomic_noexcept auto bitand
    bitor bool break case catch char char8_t char16_t char32_t class compl concept const
    consteval constexpr constinit const_cast continue co_await co_return co_yield decltype
    default delete do double dynamic_cast else enum explicit export extern false float for
    friend goto if import inline int long module mutable namespace new noexcept not not_eq
    nullptr operator or or_eq private protected public reflexpr register reinterpret_cast
    requires return short signed sizeof static static_assert static_cast struct switch
    synchronized template this thread_local throw true try typedef typeid typename union
    unsigned using virtual void volatile wchar_t while xor xor_eq
    """.split()
)


class AbiCodegenError(ValueError):
    """Invalid or unsupported ABI input."""


@dataclass
class TypeNode:
    kind: str
    cpp_type: str
    canonical: str
    scalar_kind: str = ""
    width: int = 0
    count: int = 0
    children: list[TypeNode] = field(default_factory=list)
    fields: list[str] = field(default_factory=list)
    struct_name: str = ""


@dataclass
class Function:
    original_name: str
    name: str
    selector: bytes
    signature: str
    inputs: list[tuple[str, TypeNode]]
    outputs: list[tuple[str, TypeNode]]
    helper_prefix: str


def _reject_constant(value: str) -> None:
    raise AbiCodegenError(f"non-JSON numeric constant is not permitted: {value}")


def _unique_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise AbiCodegenError(f"duplicate JSON object key: {key}")
        result[key] = value
    return result


def parse_abi_text(text: str) -> list[dict[str, Any]]:
    if len(text.encode("utf-8")) > MAX_ABI_BYTES:
        raise AbiCodegenError(f"ABI JSON exceeds {MAX_ABI_BYTES} bytes")
    try:
        root = json.loads(
            text,
            object_pairs_hook=_unique_object,
            parse_constant=_reject_constant,
        )
    except (json.JSONDecodeError, UnicodeError, RecursionError) as error:
        raise AbiCodegenError(f"invalid ABI JSON: {error}") from error
    if isinstance(root, dict):
        root = root.get("abi")
    if not isinstance(root, list):
        raise AbiCodegenError("ABI JSON root must be an array or an artifact object with an abi array")
    if len(root) > MAX_FUNCTIONS * 8:
        raise AbiCodegenError("ABI entry count exceeds the configured limit")
    entries: list[dict[str, Any]] = []
    for index, entry in enumerate(root):
        if not isinstance(entry, dict):
            raise AbiCodegenError(f"ABI entry {index} must be an object")
        entry_type = entry.get("type", "function")
        if not isinstance(entry_type, str) or entry_type not in {
            "function", "event", "error", "constructor", "fallback", "receive"
        }:
            raise AbiCodegenError(f"ABI entry {index} has an invalid type")
        if entry_type == "function":
            entries.append(entry)
    return entries


def load_abi(path: Path) -> list[dict[str, Any]]:
    try:
        with path.open("rb") as stream:
            raw = stream.read(MAX_ABI_BYTES + 1)
    except OSError as error:
        raise AbiCodegenError(f"cannot read ABI file {path}: {error}") from error
    if len(raw) > MAX_ABI_BYTES:
        raise AbiCodegenError(f"ABI JSON exceeds {MAX_ABI_BYTES} bytes")
    try:
        return parse_abi_text(raw.decode("utf-8"))
    except UnicodeDecodeError as error:
        raise AbiCodegenError("ABI JSON must be UTF-8") from error


def _identifier(value: str, fallback: str) -> str:
    candidate = re.sub(r"[^A-Za-z0-9_]", "_", value)
    candidate = re.sub(r"_+", "_", candidate).strip("_")
    if not candidate:
        candidate = fallback
    if candidate[0].isdigit():
        candidate = "value_" + candidate
    if candidate in CPP_KEYWORDS:
        candidate += "_value"
    return candidate


def _namespace_parts(namespace: str) -> list[str]:
    parts = namespace.split("::")
    if not parts or any(not re.fullmatch(r"[A-Za-z][A-Za-z0-9_]*", part) for part in parts):
        raise AbiCodegenError("namespace must contain only non-keyword C++ identifier segments")
    if any(part in CPP_KEYWORDS for part in parts):
        raise AbiCodegenError("namespace contains a C++ keyword")
    return parts


def _module_name(module_name: str) -> list[str]:
    parts = module_name.split(".")
    if not parts or any(not re.fullmatch(r"[A-Za-z][A-Za-z0-9_]*", part) for part in parts):
        raise AbiCodegenError("module name must contain dot-separated C++ identifier segments")
    if any(part in CPP_KEYWORDS for part in parts):
        raise AbiCodegenError("module name contains a C++ keyword")
    return parts


def keccak256(data: bytes) -> bytes:
    """Ethereum Keccak-256 (legacy Keccak padding, not NIST SHA3-256)."""
    mask = (1 << 64) - 1
    rotations = (
        0, 1, 62, 28, 27,
        36, 44, 6, 55, 20,
        3, 10, 43, 25, 39,
        41, 45, 15, 21, 8,
        18, 2, 61, 56, 14,
    )
    rounds = (
        0x0000000000000001, 0x0000000000008082, 0x800000000000808A,
        0x8000000080008000, 0x000000000000808B, 0x0000000080000001,
        0x8000000080008081, 0x8000000000008009, 0x000000000000008A,
        0x0000000000000088, 0x0000000080008009, 0x000000008000000A,
        0x000000008000808B, 0x800000000000008B, 0x8000000000008089,
        0x8000000000008003, 0x8000000000008002, 0x8000000000000080,
        0x000000000000800A, 0x800000008000000A, 0x8000000080008081,
        0x8000000000008080, 0x0000000080000001, 0x8000000080008008,
    )

    def rotate(value: int, amount: int) -> int:
        if amount == 0:
            return value
        return ((value << amount) | (value >> (64 - amount))) & mask

    def permutation(state: list[int]) -> None:
        for constant in rounds:
            columns = [
                state[x] ^ state[x + 5] ^ state[x + 10] ^ state[x + 15] ^ state[x + 20]
                for x in range(5)
            ]
            delta = [
                columns[(x - 1) % 5] ^ rotate(columns[(x + 1) % 5], 1)
                for x in range(5)
            ]
            for y in range(5):
                for x in range(5):
                    state[x + 5 * y] ^= delta[x]
            moved = [0] * 25
            for y in range(5):
                for x in range(5):
                    moved[y + 5 * ((2 * x + 3 * y) % 5)] = rotate(
                        state[x + 5 * y], rotations[x + 5 * y]
                    )
            for y in range(5):
                for x in range(5):
                    state[x + 5 * y] = (
                        moved[x + 5 * y]
                        ^ ((~moved[(x + 1) % 5 + 5 * y]) & moved[(x + 2) % 5 + 5 * y])
                    ) & mask
            state[0] ^= constant

    rate = 136
    padded = bytearray(data)
    padded.append(0x01)
    padded.extend(b"\x00" * ((rate - (len(padded) % rate)) % rate))
    padded[-1] |= 0x80
    state = [0] * 25
    for offset in range(0, len(padded), rate):
        block = padded[offset : offset + rate]
        for index in range(rate // 8):
            state[index] ^= int.from_bytes(block[index * 8 : index * 8 + 8], "little")
        permutation(state)
    return b"".join(lane.to_bytes(8, "little") for lane in state)[:32]


def selector(signature: str) -> bytes:
    try:
        canonical = signature.encode("ascii")
    except UnicodeEncodeError as error:
        raise AbiCodegenError("canonical function signatures must be ASCII") from error
    return keccak256(canonical)[:4]


def _array_suffixes(type_name: str) -> tuple[str, list[int | None]]:
    suffixes: list[int | None] = []
    remaining = type_name
    while remaining.endswith("]"):
        opening = remaining.rfind("[")
        if opening < 0:
            raise AbiCodegenError(f"malformed ABI array type: {type_name}")
        count_text = remaining[opening + 1 : -1]
        if count_text == "":
            suffixes.append(None)
        elif count_text.isdigit():
            count = int(count_text)
            if count < 1 or count > MAX_ARRAY_COUNT:
                raise AbiCodegenError(f"fixed array count must be 1..{MAX_ARRAY_COUNT}: {type_name}")
            suffixes.append(count)
        else:
            raise AbiCodegenError(f"malformed ABI array type: {type_name}")
        remaining = remaining[:opening]
    if "[" in remaining or "]" in remaining:
        raise AbiCodegenError(f"malformed ABI array type: {type_name}")
    return remaining, list(reversed(suffixes))


def _field_names(components: list[dict[str, Any]]) -> list[str]:
    names: list[str] = []
    used: set[str] = set()
    for index, component in enumerate(components):
        raw = component.get("name", "")
        name = _identifier(raw if isinstance(raw, str) else "", f"field_{index}")
        if name in used:
            name = f"{name}_{index}"
            while name in used:
                name += "_"
        used.add(name)
        names.append(name)
    return names


def parse_type(
    parameter: dict[str, Any],
    function_name: str,
    path: str,
    depth: int = 0,
) -> TypeNode:
    raw_type = parameter.get("type")
    if not isinstance(raw_type, str) or not raw_type:
        raise AbiCodegenError(f"parameter {path} has no valid type")
    base, suffixes = _array_suffixes(raw_type)
    node_depth = depth + len(suffixes) + 1
    if node_depth >= MAX_DEPTH:
        raise AbiCodegenError("ABI type nesting exceeds the 32-level limit")
    components = parameter.get("components", [])
    if base == "tuple":
        if not isinstance(components, list) or not components:
            raise AbiCodegenError(f"tuple parameter {path} requires non-empty components")
        if len(components) > MAX_PARAMETERS:
            raise AbiCodegenError(f"tuple parameter {path} exceeds {MAX_PARAMETERS} components")
        if any(not isinstance(component, dict) for component in components):
            raise AbiCodegenError(f"tuple parameter {path} components must be objects")
        names = _field_names(components)
        children = [
            parse_type(component, function_name, f"{path}_c{index}", node_depth)
            for index, component in enumerate(components)
        ]
        struct_name = "Tuple_" + _identifier(function_name, "function") + "_" + _identifier(path, "value")
        node = TypeNode(
            kind="tuple",
            cpp_type=struct_name,
            canonical="(" + ",".join(child.canonical for child in children) + ")",
            children=children,
            fields=names,
            struct_name=struct_name,
        )
    else:
        if components not in ([], None):
            raise AbiCodegenError(f"non-tuple parameter {path} cannot declare components")
        match = re.fullmatch(r"(u?int)([0-9]*)", base)
        fixed_bytes = re.fullmatch(r"bytes([0-9]+)", base)
        if base == "address":
            node = TypeNode("scalar", "onchain::core::Address", "address", "Address")
        elif base == "bool":
            node = TypeNode("scalar", "bool", "bool", "Bool")
        elif match:
            signed = match.group(1) == "int"
            width = int(match.group(2) or "256")
            if width < 8 or width > 256 or width % 8:
                raise AbiCodegenError(f"integer width must be a multiple of 8 in 8..256: {base}")
            node = TypeNode(
                "scalar",
                "onchain::encoding::abi::SignedWord" if signed else "onchain::core::UInt256",
                ("int" if signed else "uint") + str(width),
                "Signed" if signed else "Unsigned",
                width,
            )
        elif fixed_bytes:
            width = int(fixed_bytes.group(1))
            if width < 1 or width > 32:
                raise AbiCodegenError(f"fixed bytes width must be 1..32: {base}")
            node = TypeNode(
                "scalar", f"std::array<std::uint8_t, {width}>", f"bytes{width}", "FixedBytes", width
            )
        elif base == "bytes":
            node = TypeNode("scalar", "std::vector<std::uint8_t>", "bytes", "DynamicBytes")
        elif base == "string":
            node = TypeNode("scalar", "std::string", "string", "String")
        elif base == "function":
            node = TypeNode(
                "scalar", "std::array<std::uint8_t, 24>", "function", "Function", 0
            )
        else:
            raise AbiCodegenError(f"unsupported Solidity ABI type: {base}")
    for count in suffixes:
        node = TypeNode(
            kind="array",
            cpp_type=f"std::vector<{node.cpp_type}>",
            canonical=node.canonical + ("[]" if count is None else f"[{count}]"),
            count=0 if count is None else count,
            children=[node],
        )
    return node


def _function_records(
    entries: list[dict[str, Any]],
) -> list[tuple[str, list[dict[str, Any]], list[dict[str, Any]], bytes, str]]:
    records: list[tuple[str, list[dict[str, Any]], list[dict[str, Any]], bytes, str]] = []
    seen_signatures: set[str] = set()
    seen_selectors: set[bytes] = set()
    for index, entry in enumerate(entries):
        name = entry.get("name")
        if not isinstance(name, str) or not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", name):
            raise AbiCodegenError(f"function entry {index} has no valid Solidity identifier")
        mutability = entry.get("stateMutability", "nonpayable")
        legacy_payable = entry.get("payable", False)
        if not isinstance(mutability, str) or mutability not in {
            "pure", "view", "nonpayable", "payable"
        }:
            raise AbiCodegenError(f"function {name} has invalid stateMutability")
        if not isinstance(legacy_payable, bool):
            raise AbiCodegenError(f"function {name} has invalid legacy payable flag")
        if mutability == "payable" or legacy_payable:
            raise AbiCodegenError(f"payable function {name} is unsupported: Call has no value field")
        inputs = entry.get("inputs", [])
        outputs = entry.get("outputs", [])
        if not isinstance(inputs, list) or not isinstance(outputs, list):
            raise AbiCodegenError(f"function {name} inputs and outputs must be arrays")
        if len(inputs) > MAX_PARAMETERS or len(outputs) > MAX_PARAMETERS:
            raise AbiCodegenError(f"function {name} exceeds {MAX_PARAMETERS} inputs or outputs")
        if any(not isinstance(parameter, dict) for parameter in inputs + outputs):
            raise AbiCodegenError(f"function {name} parameters and outputs must be objects")
        function_name = _identifier(name, "function")
        canonical = [
            parse_type(param, function_name, f"p{param_index}").canonical
            for param_index, param in enumerate(inputs)
        ]
        for output_index, output in enumerate(outputs):
            parse_type(output, function_name, f"o{output_index}")
        signature = f"{name}({','.join(canonical)})"
        if signature in seen_signatures:
            raise AbiCodegenError(f"duplicate ABI function signature: {signature}")
        selector_bytes = selector(signature)
        if selector_bytes in seen_selectors:
            raise AbiCodegenError(f"four-byte selector collision: {signature}")
        seen_signatures.add(signature)
        seen_selectors.add(selector_bytes)
        records.append((name, inputs, outputs, selector_bytes, signature))
    if len(records) > MAX_FUNCTIONS:
        raise AbiCodegenError(f"ABI has more than {MAX_FUNCTIONS} functions")
    return records


def _make_functions(entries: list[dict[str, Any]]) -> list[Function]:
    records = _function_records(entries)
    safe_names = [_identifier(record[0], "function") for record in records]
    safe_names = [
        f"function_{name}"
        if name in {"Failure", "PreparedCall", "prepare", "abi", "aggregate", "core", "Selector"}
        or name.startswith(("Tuple_", "Result_", "decodeResult_", "extract_", "selector_", "schema_", "node_", "validate_"))
        else name
        for name in safe_names
    ]
    name_counts = Counter(safe_names)
    functions: list[Function] = []
    used_names: set[str] = set()
    for index, (original, inputs, outputs, selector_bytes, signature) in enumerate(records):
        base_name = safe_names[index]
        name = (
            f"{base_name}_{selector_bytes.hex()}"
            if name_counts[base_name] > 1
            else base_name
        )
        if name in used_names:
            name = f"{name}_{index}"
            while name in used_names:
                name += "_"
        used_names.add(name)
        names = _field_names(inputs)
        reserved = {"token", "generatedSchema", "generatedValue", "remainingNodes", "remainingBytes"}
        reserved.update(f"valid_p{param_index}" for param_index in range(len(inputs)))
        for param_index, parameter_name in enumerate(names):
            candidate = parameter_name
            if candidate in reserved:
                candidate = f"{candidate}_arg"
            while candidate in reserved:
                candidate = f"{candidate}_{param_index}"
            names[param_index] = candidate
            reserved.add(candidate)
        parsed = [
            (names[param_index], parse_type(
                param, name, f"p{param_index}"
            ))
            for param_index, param in enumerate(inputs)
        ]
        input_schema_nodes = 1 + sum(_schema_node_count(node) for _, node in parsed)
        if input_schema_nodes > MAX_SCHEMA_NODES:
            raise AbiCodegenError(
                f"function {original} input schema exceeds {MAX_SCHEMA_NODES} nodes"
            )
        output_names = _field_names(outputs)
        parsed_outputs = [
            (output_names[output_index], parse_type(output, name, f"o{output_index}"))
            for output_index, output in enumerate(outputs)
        ]
        if parsed_outputs:
            output_schema_nodes = 1 + sum(
                _schema_node_count(node) for _, node in parsed_outputs
            )
            if output_schema_nodes > MAX_SCHEMA_NODES:
                raise AbiCodegenError(
                    f"function {original} output schema exceeds {MAX_SCHEMA_NODES} nodes"
                )
        functions.append(
            Function(
                original, name, selector_bytes, signature, parsed, parsed_outputs, f"{name}_p"
            )
        )
    return functions


def _collect_structs(node: TypeNode, structs: list[TypeNode]) -> None:
    for index, child in enumerate(node.children):
        _collect_structs(child, structs)
    if node.kind == "tuple":
        structs.append(node)


def _schema_name(prefix: str) -> str:
    return f"schema_{prefix}"


def _node_name(prefix: str) -> str:
    return f"node_{prefix}"


def _validation_code(node: TypeNode, prefix: str) -> list[str]:
    name = f"validate_{prefix}"
    lines: list[str] = []
    if node.kind == "scalar":
        dynamic = node.scalar_kind in ("DynamicBytes", "String")
        value_parameter = (
            f"const {node.cpp_type}& value" if dynamic else f"const {node.cpp_type}&"
        )
        bytes_parameter = "std::size_t& remainingBytes" if dynamic else "std::size_t&"
        lines.extend(
            [
                f"auto {name}({value_parameter}, std::size_t& remainingNodes,",
                f"    {bytes_parameter}) -> std::expected<void, abi::Error>",
                "{",
                "    if (remainingNodes == 0) {",
                "        return std::unexpected{abi::Error::SizeLimit};",
                "    }",
                "    --remainingNodes;",
            ]
        )
        if dynamic:
            lines.extend(
                [
                    "    if (value.size() > remainingBytes) {",
                    "        return std::unexpected{abi::Error::SizeLimit};",
                    "    }",
                    "    remainingBytes -= value.size();",
                ]
            )
        lines.extend(["    return {};", "}"])
        return lines

    if node.kind == "array":
        child_prefix = prefix + "_element"
        lines.extend(_validation_code(node.children[0], child_prefix))
        lines.extend(
            [
                f"auto {name}(const {node.cpp_type}& value, std::size_t& remainingNodes,",
                "    std::size_t& remainingBytes) -> std::expected<void, abi::Error>",
                "{",
                "    if (remainingNodes == 0) {",
                "        return std::unexpected{abi::Error::SizeLimit};",
                "    }",
                "    --remainingNodes;",
                "    if (value.size() > remainingNodes) {",
                "        return std::unexpected{abi::Error::SizeLimit};",
                "    }",
                "    for (const auto& element : value) {",
                f"        auto valid = validate_{child_prefix}(element, remainingNodes, remainingBytes);",
                "        if (!valid) {",
                "            return valid;",
                "        }",
                "    }",
                "    return {};",
                "}",
            ]
        )
        return lines

    child_prefixes = [f"{prefix}_c{index}" for index in range(len(node.children))]
    for child, child_prefix in zip(node.children, child_prefixes):
        lines.extend(_validation_code(child, child_prefix))
    lines.extend(
        [
            f"auto {name}(const {node.cpp_type}& value, std::size_t& remainingNodes,",
            "    std::size_t& remainingBytes) -> std::expected<void, abi::Error>",
            "{",
            "    if (remainingNodes == 0) {",
            "        return std::unexpected{abi::Error::SizeLimit};",
            "    }",
            "    --remainingNodes;",
            f"    if ({len(node.children)} > remainingNodes) {{",
            "        return std::unexpected{abi::Error::SizeLimit};",
            "    }",
        ]
    )
    for child_prefix, field_name in zip(child_prefixes, node.fields):
        lines.extend(
            [
                f"    auto valid_{field_name} = validate_{child_prefix}(value.{field_name},",
                "        remainingNodes, remainingBytes);",
                f"    if (!valid_{field_name}) {{",
                f"        return valid_{field_name};",
                "    }",
            ]
        )
    lines.extend(["    return {};", "}"])
    return lines


def _schema_node_count(node: TypeNode) -> int:
    return 1 + sum(_schema_node_count(child) for child in node.children)


def _result_type(function: Function) -> str:
    if not function.outputs:
        return "void"
    if len(function.outputs) == 1:
        return function.outputs[0][1].cpp_type
    return f"Result_{function.name}"


def _helper_code(node: TypeNode, prefix: str) -> list[str]:
    lines: list[str] = []
    if node.kind == "scalar":
        lines.extend(
            [
                f"auto {_schema_name(prefix)}() -> aggregate::Schema",
                "{",
                "    return aggregate::Schema{",
                "        .kind = aggregate::Kind::Scalar,",
                f"        .scalar = abi::ScalarType{{abi::ScalarKind::{node.scalar_kind}, {node.width}}}}};",
                "}",
            ]
        )
        conversion = "value"
        if node.scalar_kind in ("FixedBytes", "Function"):
            conversion = "abi::Bytes{value.begin(), value.end()}"
        elif node.scalar_kind == "DynamicBytes":
            conversion = "abi::Bytes{value}"
        lines.extend(
            [
                f"auto {_node_name(prefix)}(const {node.cpp_type}& value) -> aggregate::Node",
                "{",
                f"    return aggregate::Node{{abi::ScalarValue{{{conversion}}}}};",
                "}",
            ]
        )
        return lines
    if node.kind == "array":
        child_prefix = prefix + "_element"
        lines.extend(_helper_code(node.children[0], child_prefix))
        kind = "DynamicArray" if node.count == 0 else "FixedArray"
        lines.extend(
            [
                f"auto {_schema_name(prefix)}() -> aggregate::Schema",
                "{",
                "    return aggregate::Schema{",
                f"        .kind = aggregate::Kind::{kind},",
                f"        .count = {node.count},",
                f"        .children = {{{_schema_name(child_prefix)}()}}}};",
                "}",
                f"auto {_node_name(prefix)}(const {node.cpp_type}& value) -> aggregate::Node",
                "{",
                "    aggregate::Node::Children children{};",
                "    children.reserve(value.size());",
                "    for (const auto& element : value) {",
                f"        children.push_back({_node_name(child_prefix)}(element));",
                "    }",
                "    return aggregate::Node{std::move(children)};",
                "}",
            ]
        )
        return lines
    child_prefixes = [f"{prefix}_c{index}" for index in range(len(node.children))]
    for child, child_prefix in zip(node.children, child_prefixes):
        lines.extend(_helper_code(child, child_prefix))
    schema_children = ", ".join(f"{_schema_name(child)}()" for child in child_prefixes)
    node_children = ", ".join(
        f"{_node_name(child)}(value.{field_name})"
        for child, field_name in zip(child_prefixes, node.fields)
    )
    lines.extend(
        [
            f"auto {_schema_name(prefix)}() -> aggregate::Schema",
            "{",
            "    return aggregate::Schema{",
            "        .kind = aggregate::Kind::Tuple,",
            f"        .children = {{{schema_children}}}}};",
            "}",
            f"auto {_node_name(prefix)}(const {node.cpp_type}& value) -> aggregate::Node",
            "{",
            f"    return aggregate::Node{{aggregate::Node::Children{{{node_children}}}}};",
            "}",
        ]
    )
    return lines


def _schema_code(node: TypeNode, prefix: str) -> list[str]:
    lines: list[str] = []
    if node.kind == "scalar":
        return [
            f"auto {_schema_name(prefix)}() -> aggregate::Schema",
            "{",
            "    return aggregate::Schema{",
            "        .kind = aggregate::Kind::Scalar,",
            f"        .scalar = abi::ScalarType{{abi::ScalarKind::{node.scalar_kind}, {node.width}}}}};",
            "}",
        ]
    if node.kind == "array":
        child_prefix = prefix + "_element"
        lines.extend(_schema_code(node.children[0], child_prefix))
        kind = "DynamicArray" if node.count == 0 else "FixedArray"
        lines.extend(
            [
                f"auto {_schema_name(prefix)}() -> aggregate::Schema",
                "{",
                "    return aggregate::Schema{",
                f"        .kind = aggregate::Kind::{kind},",
                f"        .count = {node.count},",
                f"        .children = {{{_schema_name(child_prefix)}()}}}};",
                "}",
            ]
        )
        return lines
    child_prefixes = [f"{prefix}_c{index}" for index in range(len(node.children))]
    for child, child_prefix in zip(node.children, child_prefixes):
        lines.extend(_schema_code(child, child_prefix))
    schema_children = ", ".join(f"{_schema_name(child)}()" for child in child_prefixes)
    lines.extend(
        [
            f"auto {_schema_name(prefix)}() -> aggregate::Schema",
            "{",
            "    return aggregate::Schema{",
            "        .kind = aggregate::Kind::Tuple,",
            f"        .children = {{{schema_children}}}}};",
            "}",
        ]
    )
    return lines


def _extract_code(node: TypeNode, prefix: str) -> list[str]:
    name = f"extract_{prefix}"
    lines: list[str] = []
    if node.kind == "scalar":
        lines.extend(
            [
                f"auto {name}(aggregate::Node& node) -> std::expected<{node.cpp_type}, abi::Error>",
                "{",
                "    auto* scalar = std::get_if<abi::ScalarValue>(&node.data);",
                "    if (!scalar) {",
                "        return std::unexpected{abi::Error::InvalidType};",
                "    }",
            ]
        )
        if node.scalar_kind in ("FixedBytes", "Function"):
            width = node.width if node.scalar_kind == "FixedBytes" else 24
            lines.extend(
                [
                    "    auto* bytes = std::get_if<abi::Bytes>(scalar);",
                    f"    if (!bytes || bytes->size() != {width}) {{",
                    "        return std::unexpected{abi::Error::InvalidType};",
                    "    }",
                    f"    std::array<std::uint8_t, {width}> result{{}};",
                    "    for (std::size_t index{}; index < bytes->size(); ++index) {",
                    "        result[index] = (*bytes)[index];",
                    "    }",
                    "    return result;",
                ]
            )
        else:
            value_type = {
                "Unsigned": "core::UInt256",
                "Signed": "abi::SignedWord",
                "Address": "core::Address",
                "Bool": "bool",
                "DynamicBytes": "abi::Bytes",
                "String": "std::string",
            }[node.scalar_kind]
            lines.extend(
                [
                    f"    auto* value = std::get_if<{value_type}>(scalar);",
                    "    if (!value) {",
                    "        return std::unexpected{abi::Error::InvalidType};",
                    "    }",
                    "    return std::move(*value);",
                ]
            )
        lines.append("}")
        return lines

    if node.kind == "array":
        child_prefix = prefix + "_element"
        lines.extend(_extract_code(node.children[0], child_prefix))
        lines.extend(
            [
                f"auto {name}(aggregate::Node& node) -> std::expected<{node.cpp_type}, abi::Error>",
                "{",
                "    auto* children = std::get_if<aggregate::Node::Children>(&node.data);",
                "    if (!children) {",
                "        return std::unexpected{abi::Error::InvalidType};",
                "    }",
            ]
        )
        if node.count > 0:
            lines.extend(
                [
                    f"    if (children->size() != {node.count}) {{",
                    "        return std::unexpected{abi::Error::InvalidType};",
                    "    }",
                ]
            )
        lines.extend(
            [
                f"    {node.cpp_type} result{{}};",
                "    result.reserve(children->size());",
                "    for (auto& child : *children) {",
                f"        auto value = extract_{child_prefix}(child);",
                "        if (!value) {",
                "            return std::unexpected{value.error()};",
                "        }",
                "        result.push_back(std::move(*value));",
                "    }",
                "    return result;",
                "}",
            ]
        )
        return lines

    child_prefixes = [f"{prefix}_c{index}" for index in range(len(node.children))]
    for child, child_prefix in zip(node.children, child_prefixes):
        lines.extend(_extract_code(child, child_prefix))
    lines.extend(
        [
            f"auto {name}(aggregate::Node& node) -> std::expected<{node.cpp_type}, abi::Error>",
            "{",
            "    auto* children = std::get_if<aggregate::Node::Children>(&node.data);",
            f"    if (!children || children->size() != {len(node.children)}) {{",
            "        return std::unexpected{abi::Error::InvalidType};",
            "    }",
        ]
    )
    for index, (child_prefix, _) in enumerate(zip(child_prefixes, node.fields)):
        lines.extend(
            [
                f"    auto field_{index} = extract_{child_prefix}((*children)[{index}]);",
                f"    if (!field_{index}) {{",
                f"        return std::unexpected{{field_{index}.error()}};",
                "    }",
            ]
        )
    values = ", ".join(f"std::move(*field_{index})" for index in range(len(node.fields)))
    lines.extend([f"    return {node.cpp_type}{{{values}}};", "}"])
    return lines


def generate(
    entries: list[dict[str, Any]],
    module_name: str,
    namespace: str,
) -> tuple[str, str]:
    module_parts = _module_name(module_name)
    namespace_parts = _namespace_parts(namespace)
    functions = _make_functions(entries)
    if not functions:
        raise AbiCodegenError("ABI contains no function entries to generate")

    structs: list[TypeNode] = []
    for function in functions:
        for _, node in function.inputs + function.outputs:
            _collect_structs(node, structs)

    interface = [
        "module;",
        "",
        "#include <array>",
        "#include <cstdint>",
        "#include <expected>",
        "#include <span>",
        "#include <string>",
        "#include <variant>",
        "#include <vector>",
        "",
        f"export module {'.'.join(module_parts)};",
        "",
        "import onchain.core;",
        "import onchain.encoding.abi;",
        "import onchain.encoding.abi.aggregate;",
        "import onchain.evm.contract;",
        "",
        f"export namespace {'::'.join(namespace_parts)} {{",
        "",
        "using Failure = std::variant<onchain::evm::contract::Error, onchain::encoding::abi::Error>;",
        "using PreparedCall = std::expected<onchain::evm::contract::Call, Failure>;",
        "",
    ]
    for node in structs:
        interface.append(f"struct {node.struct_name} final {{")
        for field_name, child in zip(node.fields, node.children):
            interface.append(f"    {child.cpp_type} {field_name};")
        interface.extend(["};", ""])
    for function in functions:
        if len(function.outputs) > 1:
            interface.append(f"struct Result_{function.name} final {{")
            for field_name, node in function.outputs:
                interface.append(f"    {node.cpp_type} {field_name};")
            interface.extend(["};", ""])
    for function in functions:
        parameters = ["onchain::evm::contract::Target token"]
        for name, node in function.inputs:
            if node.cpp_type == "bool":
                parameters.append(f"bool {name}")
            else:
                parameters.append(f"const {node.cpp_type}& {name}")
        interface.extend(
            [
                "[[nodiscard]] auto " + function.name + "(",
                "    " + ",\n    ".join(parameters),
                ") -> PreparedCall;",
                "",
                f"[[nodiscard]] auto decodeResult_{function.name}(",
                "    std::span<const std::uint8_t> encoded)",
                f"    -> std::expected<{_result_type(function)}, onchain::encoding::abi::Error>;",
                "",
            ]
        )
    interface.extend(["}", ""])

    implementation = [
        "module;",
        "",
        "#include <array>",
        "#include <cstddef>",
        "#include <cstdint>",
        "#include <expected>",
        "#include <span>",
        "#include <string>",
        "#include <utility>",
        "#include <variant>",
        "#include <vector>",
        "",
        f"module {'.'.join(module_parts)};",
        "",
        "import onchain.core;",
        "import onchain.encoding.abi;",
        "import onchain.encoding.abi.aggregate;",
        "import onchain.evm.contract;",
        "",
        f"namespace {'::'.join(namespace_parts)} {{",
        "",
        "namespace {",
        "",
        "namespace abi = onchain::encoding::abi;",
        "namespace aggregate = onchain::encoding::abi::aggregate;",
        "namespace core = onchain::core;",
        "using Selector = std::array<std::uint8_t, 4>;",
        "",
        "auto prepare(",
        "    onchain::evm::contract::Target token, const Selector& selector,",
        "    const aggregate::Schema& schema, const aggregate::Node& value) -> PreparedCall",
        "{",
        "    const auto parameters = aggregate::encode(schema, value);",
        "    if (!parameters) {",
        "        return std::unexpected{Failure{parameters.error()}};",
        "    }",
        "    auto call = onchain::evm::contract::bindCall(token, selector, *parameters);",
        "    if (!call) {",
        "        return std::unexpected{Failure{call.error()}};",
        "    }",
        "    return std::move(*call);",
        "}",
        "",
    ]
    for function in functions:
        for index, (_, node) in enumerate(function.inputs):
            prefix = f"{function.helper_prefix}{index}"
            implementation.extend(_validation_code(node, prefix))
            implementation.append("")
            implementation.extend(_helper_code(node, prefix))
            implementation.append("")
    for function in functions:
        for index, (_, node) in enumerate(function.outputs):
            prefix = f"{function.name}_o{index}"
            implementation.extend(_schema_code(node, prefix))
            implementation.append("")
            implementation.extend(_extract_code(node, prefix))
            implementation.append("")
    for function in functions:
        selector_values = ", ".join(f"0x{value:02x}" for value in function.selector)
        implementation.extend(
            [
                f"constexpr Selector selector_{function.name}{{{selector_values}}};",
            ]
        )
    implementation.extend(["", "}", ""])
    for function in functions:
        parameters = ["onchain::evm::contract::Target token"]
        arguments = []
        for index, (name, node) in enumerate(function.inputs):
            if node.cpp_type == "bool":
                parameters.append(f"bool {name}")
            else:
                parameters.append(f"const {node.cpp_type}& {name}")
            arguments.append(f"node_{function.helper_prefix}{index}({name})")
        schema_children = ", ".join(
            f"schema_{function.helper_prefix}{index}()"
            for index in range(len(function.inputs))
        )
        value_children = ", ".join(arguments)
        validation_lines: list[str] = []
        if function.inputs:
            validation_lines.extend(
                [
                    "    std::size_t remainingNodes = aggregate::maximumNodes - 1;",
                    "    std::size_t remainingBytes = abi::maximumEncodedSize;",
                ]
            )
            for index, (name, _) in enumerate(function.inputs):
                validation_lines.extend(
                    [
                        f"    auto valid_p{index} = validate_{function.helper_prefix}{index}(",
                        f"        {name}, remainingNodes, remainingBytes);",
                        f"    if (!valid_p{index}) {{",
                        f"        return std::unexpected{{Failure{{valid_p{index}.error()}}}};",
                        "    }",
                    ]
                )
        implementation.extend(
            [
                f"auto {function.name}(",
                "    " + ",\n    ".join(parameters),
                ") -> PreparedCall",
                "{",
                *validation_lines,
                "    const auto generatedSchema = aggregate::Schema{",
                "        .kind = aggregate::Kind::Tuple,",
                f"        .children = {{{schema_children}}}}};",
                "    const auto generatedValue = aggregate::Node{",
                f"        aggregate::Node::Children{{{value_children}}}}};",
                f"    return prepare(token, selector_{function.name}, generatedSchema, generatedValue);",
                "}",
                "",
            ]
        )
    for function in functions:
        if not function.outputs:
            implementation.extend(
                [
                    f"auto decodeResult_{function.name}(std::span<const std::uint8_t> encoded)",
                    "    -> std::expected<void, abi::Error>",
                    "{",
                    "    if (!encoded.empty()) {",
                    "        return std::unexpected{abi::Error::TrailingData};",
                    "    }",
                    "    return {};",
                    "}",
                    "",
                ]
            )
            continue

        output_schema = ", ".join(
            f"schema_{function.name}_o{index}()"
            for index in range(len(function.outputs))
        )
        implementation.extend(
            [
                f"auto decodeResult_{function.name}(std::span<const std::uint8_t> encoded)",
                f"    -> std::expected<{_result_type(function)}, abi::Error>",
                "{",
                "    const auto resultSchema = aggregate::Schema{",
                "        .kind = aggregate::Kind::Tuple,",
                f"        .children = {{{output_schema}}}}};",
                "    auto decoded = aggregate::decode(resultSchema, encoded);",
                "    if (!decoded) {",
                "        return std::unexpected{decoded.error()};",
                "    }",
                "    auto* outputValues = std::get_if<aggregate::Node::Children>(&decoded->data);",
                f"    if (!outputValues || outputValues->size() != {len(function.outputs)}) {{",
                "        return std::unexpected{abi::Error::InvalidType};",
                "    }",
            ]
        )
        if len(function.outputs) == 1:
            implementation.extend(
                [
                    f"    return extract_{function.name}_o0(outputValues->front());",
                    "}",
                    "",
                ]
            )
        else:
            for index, _ in enumerate(function.outputs):
                implementation.extend(
                    [
                        f"    auto value_{index} = extract_{function.name}_o{index}(",
                        f"        (*outputValues)[{index}]);",
                        f"    if (!value_{index}) {{",
                        f"        return std::unexpected{{value_{index}.error()}};",
                        "    }",
                    ]
                )
            result_values = ", ".join(
                f"std::move(*value_{index})" for index in range(len(function.outputs))
            )
            implementation.extend(
                [f"    return Result_{function.name}{{{result_values}}};", "}", ""]
            )

    implementation.extend(["}", ""])
    return "\n".join(interface), "\n".join(implementation)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", required=True, type=Path, help="Solidity ABI JSON or artifact")
    parser.add_argument("--module-name", required=True, help="C++ module name, e.g. onchain.generated.token")
    parser.add_argument("--namespace", help="C++ namespace (defaults to module name with :: separators)")
    parser.add_argument("--output-dir", required=True, type=Path)
    parser.add_argument("--stem", help="output filename stem (defaults to final module segment)")
    args = parser.parse_args(argv)
    try:
        entries = load_abi(args.input)
        namespace = args.namespace or args.module_name.replace(".", "::")
        interface, implementation = generate(entries, args.module_name, namespace)
        stem = _identifier(args.stem or args.module_name.split(".")[-1], "bindings")
        args.output_dir.mkdir(parents=True, exist_ok=True)
        (args.output_dir / f"{stem}.cppm").write_text(interface, encoding="utf-8", newline="\n")
        (args.output_dir / f"{stem}.cpp").write_text(implementation, encoding="utf-8", newline="\n")
    except (AbiCodegenError, OSError) as error:
        print(f"abi_codegen: {error}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
