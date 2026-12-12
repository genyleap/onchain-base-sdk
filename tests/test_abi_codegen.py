import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import abi_codegen


class KeccakTests(unittest.TestCase):
    def test_empty_digest_and_ethereum_selectors(self):
        self.assertEqual(
            abi_codegen.keccak256(b"").hex(),
            "c5d2460186f7233c927e7db2dcc703c0e500b653ca82273b7bfad8045d85a470",
        )
        self.assertEqual(
            abi_codegen.selector("transfer(address,uint256)").hex(),
            "a9059cbb",
        )
        self.assertEqual(
            abi_codegen.selector(
                "safeBatchTransferFrom(address,address,uint256[],uint256[],bytes)"
            ).hex(),
            "2eb2c2d6",
        )


class AbiParsingTests(unittest.TestCase):
    def test_artifact_wrapper_and_non_function_entries(self):
        entries = abi_codegen.parse_abi_text(
            json.dumps(
                {
                    "abi": [
                        {"type": "event", "name": "Transfer", "inputs": []},
                        {"type": "function", "name": "supply", "inputs": [], "outputs": []},
                    ]
                }
            )
        )
        self.assertEqual([entry["name"] for entry in entries], ["supply"])

    def test_duplicate_json_keys_rejected(self):
        with self.assertRaisesRegex(abi_codegen.AbiCodegenError, "duplicate JSON object key"):
            abi_codegen.parse_abi_text('[{"type":"function","name":"a","name":"b"}]')

    def test_invalid_abi_entry_type_is_rejected(self):
        with self.assertRaisesRegex(abi_codegen.AbiCodegenError, "invalid type"):
            abi_codegen.parse_abi_text('[{"type":[],"name":"bad"}]')

    def test_non_ascii_signature_is_rejected(self):
        with self.assertRaisesRegex(abi_codegen.AbiCodegenError, "must be ASCII"):
            abi_codegen.selector("tök()")

    def test_invalid_mutability_is_rejected(self):
        entries = [
            {
                "type": "function",
                "name": "call",
                "stateMutability": "unknown",
                "inputs": [],
                "outputs": [],
            }
        ]
        with self.assertRaisesRegex(abi_codegen.AbiCodegenError, "stateMutability"):
            abi_codegen.generate(entries, "onchain.generated.test", "example::bindings")

    def test_array_and_tuple_canonical_types(self):
        parameter = {
            "name": "items",
            "type": "tuple[][2]",
            "components": [
                {"name": "owner", "type": "address"},
                {"name": "values", "type": "uint16[3][]"},
            ],
        }
        node = abi_codegen.parse_type(parameter, "setItems", "p0")
        self.assertEqual(node.canonical, "(address,uint16[3][])[][2]")
        self.assertEqual(node.cpp_type, "std::vector<std::vector<Tuple_setItems_p0>>")

    def test_tuple_field_names_are_globally_unique(self):
        components = [
            {"name": "field"},
            {"name": "field"},
            {"name": "field_1"},
            {"name": "field_1"},
        ]
        self.assertEqual(
            abi_codegen._field_names(components),
            ["field", "field_1", "field_1_2", "field_1_3"],
        )

    def test_integer_widths_and_signed_values(self):
        unsigned = abi_codegen.parse_type({"type": "uint64"}, "f", "p0")
        signed = abi_codegen.parse_type({"type": "int128"}, "f", "p1")
        self.assertEqual(unsigned.cpp_type, "onchain::core::UInt256")
        self.assertEqual(unsigned.width, 64)
        self.assertEqual(signed.cpp_type, "onchain::encoding::abi::SignedWord")
        self.assertEqual(signed.scalar_kind, "Signed")
        with self.assertRaisesRegex(abi_codegen.AbiCodegenError, "integer width"):
            abi_codegen.parse_type({"type": "uint7"}, "f", "p0")

    def test_fixed_bytes_and_function_values(self):
        fixed = abi_codegen.parse_type({"type": "bytes4"}, "f", "p0")
        function = abi_codegen.parse_type({"type": "function"}, "f", "p1")
        self.assertEqual(fixed.cpp_type, "std::array<std::uint8_t, 4>")
        self.assertEqual(function.cpp_type, "std::array<std::uint8_t, 24>")
        self.assertEqual(function.scalar_kind, "Function")

    def test_unsupported_types_are_rejected(self):
        for type_name in ("fixed", "address[0]", "bytes33", "uint7", "tuple"):
            parameter = {"type": type_name}
            if type_name == "tuple":
                parameter["components"] = []
            with self.subTest(type_name=type_name):
                with self.assertRaises(abi_codegen.AbiCodegenError):
                    abi_codegen.parse_type(parameter, "f", "p0")

    def test_payable_functions_are_rejected(self):
        entries = [
            {
                "type": "function",
                "name": "deposit",
                "stateMutability": "payable",
                "inputs": [],
                "outputs": [],
            }
        ]
        with self.assertRaisesRegex(abi_codegen.AbiCodegenError, "payable"):
            abi_codegen.generate(entries, "onchain.generated.test", "onchain::generated::test")

        legacy = [
            {"type": "function", "name": "deposit", "payable": True, "inputs": []}
        ]
        with self.assertRaisesRegex(abi_codegen.AbiCodegenError, "payable"):
            abi_codegen.generate(legacy, "onchain.generated.test", "onchain::generated::test")

        malformed = [
            {
                "type": "function",
                "name": "bad",
                "stateMutability": [],
                "inputs": [],
            }
        ]
        with self.assertRaisesRegex(abi_codegen.AbiCodegenError, "invalid stateMutability"):
            abi_codegen.generate(malformed, "onchain.generated.test", "onchain::generated::test")

    def test_overloads_get_selector_suffixed_names(self):
        entries = [
            {"type": "function", "name": "foo", "inputs": [{"type": "uint256"}]},
            {"type": "function", "name": "foo", "inputs": [{"type": "address"}]},
        ]
        interface, _ = abi_codegen.generate(
            entries, "onchain.generated.test", "onchain::generated::test"
        )
        self.assertIn("foo_2fbebd38", interface)
        self.assertIn("foo_fdf80bda", interface)

    def test_generated_code_is_fully_scoped_and_non_shadowing(self):
        entries = [
            {
                "type": "function",
                "name": "transfer",
                "inputs": [
                    {"name": "token", "type": "address"},
                    {"name": "value", "type": "uint256"},
                ],
            }
        ]
        interface, implementation = abi_codegen.generate(
            entries, "onchain.generated.test", "example::bindings"
        )
        self.assertIn("onchain::evm::contract::Target token", interface)
        self.assertIn("token_arg", interface)
        self.assertIn("onchain::core::Address", interface)
        self.assertIn("onchain::evm::contract::bindCall", implementation)
        self.assertIn("generatedSchema", implementation)
        self.assertIn("generatedValue", implementation)

    def test_output_decoders_cover_scalars_tuples_and_multiple_values(self):
        entries = [
            {
                "type": "function",
                "name": "flag",
                "inputs": [],
                "outputs": [{"name": "enabled", "type": "bool"}],
            },
            {
                "type": "function",
                "name": "pair",
                "inputs": [],
                "outputs": [
                    {
                        "name": "value",
                        "type": "tuple",
                        "components": [
                            {"name": "owner", "type": "address"},
                            {"name": "amount", "type": "uint256"},
                        ],
                    }
                ],
            },
            {
                "type": "function",
                "name": "metadata",
                "inputs": [],
                "outputs": [
                    {"name": "name", "type": "string"},
                    {"name": "owner", "type": "address"},
                ],
            },
            {"type": "function", "name": "mutate", "inputs": [], "outputs": []},
            {
                "type": "function",
                "name": "signedValue",
                "inputs": [],
                "outputs": [{"name": "value", "type": "int128"}],
            },
            {
                "type": "function",
                "name": "fixedValue",
                "inputs": [],
                "outputs": [{"name": "value", "type": "bytes4"}],
            },
            {
                "type": "function",
                "name": "callback",
                "inputs": [],
                "outputs": [{"name": "value", "type": "function"}],
            },
            {
                "type": "function",
                "name": "data",
                "inputs": [],
                "outputs": [{"name": "value", "type": "bytes"}],
            },
        ]
        interface, implementation = abi_codegen.generate(
            entries, "onchain.generated.test", "example::bindings"
        )
        self.assertIn("decodeResult_flag", interface)
        self.assertIn("Tuple_pair_o0", interface)
        self.assertIn("Result_metadata", interface)
        self.assertIn("decodeResult_mutate", interface)
        self.assertIn("decodeResult_signedValue", interface)
        self.assertIn("decodeResult_fixedValue", interface)
        self.assertIn("decodeResult_callback", interface)
        self.assertIn("decodeResult_data", interface)
        self.assertIn("std::array<std::uint8_t, 4>", interface)
        self.assertIn("std::array<std::uint8_t, 24>", interface)
        self.assertIn("aggregate::decode(resultSchema, encoded)", implementation)
        self.assertIn("extract_pair_o0", implementation)
        self.assertIn("std::get_if<abi::SignedWord>", implementation)
        self.assertIn("std::get_if<abi::Bytes>", implementation)
        self.assertIn("std::move(*value_1)", implementation)

    def test_unsupported_output_types_are_rejected(self):
        entries = [
            {
                "type": "function",
                "name": "bad",
                "inputs": [],
                "outputs": [{"name": "value", "type": "fixed"}],
            }
        ]
        with self.assertRaisesRegex(abi_codegen.AbiCodegenError, "unsupported Solidity ABI type"):
            abi_codegen.generate(entries, "onchain.generated.test", "example::bindings")

    def test_array_nesting_is_bounded(self):
        maximum = {"type": "uint256" + "[]" * (abi_codegen.MAX_DEPTH - 2)}
        self.assertEqual(
            abi_codegen.parse_type(maximum, "f", "p0").canonical,
            "uint256" + "[]" * (abi_codegen.MAX_DEPTH - 2),
        )
        excessive = {"type": "uint256" + "[]" * (abi_codegen.MAX_DEPTH - 1)}
        with self.assertRaisesRegex(abi_codegen.AbiCodegenError, "nesting"):
            abi_codegen.parse_type(excessive, "f", "p0")

    def test_malformed_parameter_objects_are_rejected(self):
        entries = [
            {"type": "function", "name": "bad", "inputs": [None], "outputs": []}
        ]
        with self.assertRaisesRegex(abi_codegen.AbiCodegenError, "must be objects"):
            abi_codegen.generate(entries, "onchain.generated.test", "example::bindings")

    def test_generated_schema_node_count_is_bounded(self):
        components = [
            {"name": f"field_{index}", "type": "uint256"} for index in range(16)
        ]
        inputs = [
            {"name": f"item_{index}", "type": "tuple", "components": components}
            for index in range(256)
        ]
        entries = [{"type": "function", "name": "large", "inputs": inputs}]
        with self.assertRaisesRegex(abi_codegen.AbiCodegenError, "input schema exceeds"):
            abi_codegen.generate(entries, "onchain.generated.test", "example::bindings")

    def test_generated_output_schema_node_count_is_bounded(self):
        components = [
            {"name": f"field_{index}", "type": "uint256"} for index in range(16)
        ]
        outputs = [
            {"name": f"item_{index}", "type": "tuple", "components": components}
            for index in range(256)
        ]
        entries = [{"type": "function", "name": "large", "outputs": outputs}]
        with self.assertRaisesRegex(abi_codegen.AbiCodegenError, "output schema exceeds"):
            abi_codegen.generate(entries, "onchain.generated.test", "example::bindings")

    def test_generated_function_names_cannot_collide_with_helpers(self):
        entries = [
            {"type": "function", "name": "prepare", "inputs": []},
            {"type": "function", "name": "schema_transfer_p0", "inputs": []},
            {"type": "function", "name": "abi", "inputs": []},
            {"type": "function", "name": "aggregate", "inputs": []},
            {"type": "function", "name": "Selector", "inputs": []},
            {"type": "function", "name": "foo", "inputs": [{"type": "uint256"}]},
            {"type": "function", "name": "foo", "inputs": [{"type": "address"}]},
            {"type": "function", "name": "foo_2fbebd38", "inputs": []},
        ]
        interface, implementation = abi_codegen.generate(
            entries, "onchain.generated.test", "example::bindings"
        )
        self.assertIn("function_prepare(", interface)
        self.assertIn("function_schema_transfer_p0(", interface)
        self.assertIn("function_abi(", interface)
        self.assertIn("function_aggregate(", interface)
        self.assertIn("function_Selector(", interface)
        self.assertIn("foo_2fbebd38(", interface)
        self.assertIn("foo_2fbebd38_7(", interface)
        self.assertIn("return prepare(token,", implementation)

    def test_cli_writes_two_module_units(self):
        fixture = Path(__file__).resolve().parent / "fixtures" / "generated_sample_abi.json"
        with tempfile.TemporaryDirectory() as directory:
            self.assertEqual(
                abi_codegen.main(
                    [
                        "--input",
                        str(fixture),
                        "--module-name",
                        "onchain.generated.sample",
                        "--output-dir",
                        directory,
                        "--stem",
                        "sample",
                    ]
                ),
                0,
            )
            self.assertTrue((Path(directory) / "sample.cppm").is_file())
            self.assertTrue((Path(directory) / "sample.cpp").is_file())


if __name__ == "__main__":
    unittest.main()
