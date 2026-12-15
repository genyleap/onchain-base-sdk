#!/usr/bin/env python3
"""Read-only cross-check of pinned Base runtime and public verification records.

Provider-attested compilation evidence, not a local rebuild or consensus proof.
No compiler or remote source execution, no transaction submission.
"""
import copy
import json
import sys
import urllib.parse
import urllib.request

from defi_reference_probe import (
    AAVE, AAVE_PROVIDER, AAVE_ORACLE, CHAIN, V2, V2_FACTORY, V3, V3_FACTORY,
    V3_ROUTER, V3_POSITIONS, V4, V4_MANAGER, WETH, ZERO,
    addr, data, public, raw, require, keccak256,
)
from v4_native_reference_lifecycle import RUNTIMES

API = "https://sourcify.dev/server/v2/contract"
MAX_REPLY = 2 * 1024 * 1024
FIELDS = ("runtimeBytecode.onchainBytecode,runtimeBytecode.recompiledBytecode,"
          "runtimeBytecode.immutableReferences,runtimeBytecode.transformations,"
          "runtimeBytecode.transformationValues,compilation, deployment").replace(" ", "")


def verification(address):
    url = f"{API}/{CHAIN}/{address}?" + urllib.parse.urlencode({"fields": FIELDS})
    with urllib.request.urlopen(url, timeout=15) as response:
        require(response.geturl() == url, "Unexpected verification redirect")
        payload = response.read(MAX_REPLY + 1)
    require(len(payload) <= MAX_REPLY, "Oversized verification response")
    record = json.loads(payload)
    require(str(record["chainId"]) == str(CHAIN) and
            record["address"].lower() == address.lower(), "Verification identity mismatch")
    return record


def compare(record, observed):
    require(record["runtimeMatch"] in ("exact_match", "match"), "Unverified runtime")
    runtime = record["runtimeBytecode"]
    require(raw(runtime["onchainBytecode"]) == observed, "Provider runtime disagreement")
    compiled = raw(runtime["recompiledBytecode"])
    if compiled == observed:
        return "BYTE_EXACT"
    # Only immutable substitutions explicitly located by the compiler are
    # accepted. Do not mask metadata, library references or arbitrary bytes.
    require(len(compiled) == len(observed), "Runtime size mismatch")
    transformations = runtime.get("transformations") or []
    references = runtime.get("immutableReferences") or {}
    values = (runtime.get("transformationValues") or {}).get("immutables") or {}
    require(transformations, "Unexplained runtime differences")
    # Compiler AST IDs may differ between two compilations of the same
    # bytecode. Only a complete, unique bijection of whole reference
    # groups is accepted. A coincidentally matching individual offset
    # cannot establish the identity of a repeated immutable.
    reference_groups = {}
    reference_bytes = set()
    for identity, ranges in references.items():
        require(ranges, "Empty compiler reference group")
        group = []
        for entry in ranges:
            start, length = entry["start"], entry["length"]
            require(type(start) is int and type(length) is int and
                    start >= 0 and length > 0 and start + length <= len(compiled),
                    "Invalid compiler reference range")
            indexes = set(range(start, start + length))
            require(not reference_bytes.intersection(indexes), "Overlapping compiler range")
            reference_bytes.update(indexes)
            group.append((start, length))
        reference_groups[identity] = tuple(sorted(group))

    reconstructed = bytearray(compiled)
    covered = set()
    transformation_groups = {}
    for entry in transformations:
        require(entry["type"] == "replace" and entry["reason"] == "immutable",
                "Unsupported runtime transformation")
        identity, start = entry["id"], entry["offset"]
        require(type(start) is int and start >= 0 and identity in values,
                "Unqualified immutable identity")
        value = raw(values[identity])
        require(value and start + len(value) <= len(compiled), "Immutable range mismatch")
        indexes = set(range(start, start + len(value)))
        require(not covered.intersection(indexes), "Overlapping immutable range")
        require(compiled[start:start + len(value)] == bytes(len(value)),
                "Nonzero compiler immutable placeholder")
        covered.update(indexes)
        transformation_groups.setdefault(identity, []).append((start, len(value)))
        reconstructed[start:start + len(value)] = value

    require(set(transformation_groups) == set(values) and
            covered == reference_bytes, "Incomplete immutable coverage")
    matched = set()
    renamed = False
    for identity, group in transformation_groups.items():
        signature = tuple(sorted(group))
        candidates = [key for key, ranges in reference_groups.items() if ranges == signature]
        require(len(candidates) == 1 and candidates[0] not in matched,
                "Non-bijective immutable groups")
        key = candidates[0]
        require(identity not in reference_groups or key == identity,
                "Conflicting shared immutable identity")
        matched.add(key)
        renamed |= key != identity
    require(matched == set(reference_groups), "Incomplete reference group coverage")
    require(bytes(reconstructed) == observed, "Reconstructed runtime disagreement")
    return "IMMUTABLE_RANGE_RECONCILED" if renamed else "IMMUTABLE_RECONCILED"


# Previously recorded identities, not automatically trusted new deployments.
AAVE_IMPLEMENTATION = "0xf248dd0adb01e78043e8a423b8504c8129f11918"
AAVE_RUNTIMES = {
    AAVE: "ffcb26fbebbe09d9b0d8baef76a1fa218989be6c279b7acf9865d8fb6e0718ce",
    AAVE_PROVIDER: "efb34c67e8737046b820be55b2ee18d57d78eca48058175a3dde822d69b4fa69",
    AAVE_ORACLE: "abc7de2bbd6b21a5eead4ca887393fa1b311a46e89ed48d0ed4e3f12246b622b",
    AAVE_IMPLEMENTATION: "a4d2855cd851dc69a5bef2dfc99504ab6b101f29c5353a4b043eece444780771",
}


def check_address_word(result, expected, label):
    require(raw(result) == addr(expected), f"{label} identity mismatch")


def aave_links(anchor, read=public):
    # Fixed getter identities and storage observations at the same block.
    # Any upgrade requires new review rather than automatic repinning.
    slot = hex(int.from_bytes(keccak256(b"eip1967.proxy.implementation"), "big") - 1)
    check_address_word(read("eth_getStorageAt", [AAVE, slot, anchor]),
                       AAVE_IMPLEMENTATION, "Pool implementation")
    for target, signature, expected in (
        (AAVE_PROVIDER, "getPool()", AAVE),
        (AAVE_PROVIDER, "getPriceOracle()", AAVE_ORACLE),
        (AAVE, "ADDRESSES_PROVIDER()", AAVE_PROVIDER),
        (AAVE_ORACLE, "ADDRESSES_PROVIDER()", AAVE_PROVIDER),
    ):
        check_address_word(read("eth_call", [{"to": target, "data": data(signature)}, anchor]),
                           expected, signature)
    print("Pinned Aave identity links PASS 5/5", flush=True)


# Identities retained from the initial recorded reference observations.
ADDITIONAL_UNISWAP_RUNTIMES = {
    V2: "ec2a9bc649a4a1f23eee18c570628b28c03c665cdd7ebbdb3c46a6c4007959c1",
    V2_FACTORY: "bab145d02e7005f0d84c6c1639d39b799b0ea16df99ebbdaf5a14d9da820b4e0",
    V3: "ceb5b8bc35e09fc64b1c48c6b920e0d2e37d5710e4f3ef214e1a81f75acee51e",
    V3_FACTORY: "95707a4ac71f20181a63ef7d180e3c625be5d20fc8f6f980befa966bad568132",
    V3_ROUTER: "38bd640f47df62b2fd5a6755a63f4976ad847dc9b946ae0d145d21d16bb124e4",
    V3_POSITIONS: "9177a11768996e8f951e0f0013d7165134178b15b21fb9916108f995e6c564bf",
    V4: "0db83a28f61d9261b79cefd2217ab6fa26fe355a066ff609c9f606edc4bcf4f5",
}


def uniswap_links(anchor, read=public):
    links = (
        (V2, "factory()", V2_FACTORY),
        (V2, "WETH()", WETH),
        (V3, "factory()", V3_FACTORY),
        (V3, "WETH9()", WETH),
        (V3_ROUTER, "factory()", V3_FACTORY),
        (V3_ROUTER, "WETH9()", WETH),
        # This Router02 deployment does not configure a V2 factory.
        (V3_ROUTER, "factoryV2()", ZERO),
        (V3_POSITIONS, "factory()", V3_FACTORY),
        (V3_POSITIONS, "WETH9()", WETH),
        (V4, "poolManager()", V4_MANAGER),
    )
    for target, signature, expected in links:
        check_address_word(read("eth_call", [{"to": target, "data": data(signature)}, anchor]),
                           expected, signature)
    print("Pinned Uniswap identity links PASS 10/10", flush=True)


def main(scope):
    require(public("eth_chainId", []) == hex(CHAIN), "Wrong chain")
    block = public("eth_getBlockByNumber", ["finalized", False])
    anchor = {"blockHash": block["hash"], "requireCanonical": True}
    require(len(raw(block["hash"])) == 32, "Invalid block hash")
    print("Finalized anchor", block["number"], block["hash"], flush=True)
    runtimes = {
        "--read-only": RUNTIMES,
        "--aave-read-only": AAVE_RUNTIMES,
        "--uniswap-read-only": ADDITIONAL_UNISWAP_RUNTIMES,
        "--all-read-only": {**RUNTIMES, **AAVE_RUNTIMES, **ADDITIONAL_UNISWAP_RUNTIMES},
    }[scope]
    if scope in ("--aave-read-only", "--all-read-only"):
        aave_links(anchor)
    if scope in ("--uniswap-read-only", "--all-read-only"):
        uniswap_links(anchor)
    successes = 0
    for address, digest in runtimes.items():
        try:
            observed = raw(public("eth_getCode", [address, anchor]))
            require(observed and keccak256(observed).hex() == digest, "Pinned runtime mismatch")
            record = verification(address)
            result = compare(record, observed)
            compilation = record["compilation"]
            print(address, compilation["name"], compilation["compilerVersion"],
                  record["runtimeMatch"], result, digest, flush=True)
            successes += 1
        except (OSError, ValueError, KeyError, TypeError, RuntimeError) as error:
            print(address, "UNQUALIFIED", str(error), flush=True)
    require(public("eth_getBlockByNumber", [block["number"], False])["hash"] ==
            block["hash"], "Anchor changed")
    print(f"Provider compilation/runtime comparison {successes}/{len(runtimes)}", flush=True)
    return 0 if successes == len(runtimes) else 1


def self_test():
    # Synthetic bytes only; no public RPC, executable input or source loading.
    observed = bytes.fromhex("60016002")
    base = {
        "runtimeMatch": "match",
        "runtimeBytecode": {
            "onchainBytecode": "0x60016002",
            "recompiledBytecode": "0x60006002",
            "immutableReferences": {"1": [{"start": 1, "length": 1}]},
            "transformations": [{"id": "1", "offset": 1, "reason": "immutable", "type": "replace"}],
            "transformationValues": {"immutables": {"1": "0x01"}},
        },
    }
    require(compare(base, observed) == "IMMUTABLE_RECONCILED", "Immutable fixture mismatch")
    exact = copy.deepcopy(base)
    exact["runtimeBytecode"]["recompiledBytecode"] = "0x60016002"
    require(compare(exact, observed) == "BYTE_EXACT", "Exact fixture mismatch")

    def reject(label, mutate):
        changed = copy.deepcopy(base)
        mutate(changed["runtimeBytecode"])
        try:
            compare(changed, observed)
        except RuntimeError:
            return
        raise RuntimeError(f"Unexpected acceptance: {label}")

    reject("provider disagreement", lambda r: r.update(onchainBytecode="0x60026002"))
    reject("wrong reference identity", lambda r: r["transformations"][0].update(id="2"))
    reject("wrong reference range", lambda r: r["transformations"][0].update(offset=3))
    reject("metadata masking", lambda r: r["transformations"][0].update(reason="cborAuxdata"))
    reject("overlapping range", lambda r: r["transformations"].append(r["transformations"][0]))
    reject("unexplained byte", lambda r: r.update(recompiledBytecode="0x60006003"))
    reject("nonzero placeholder", lambda r: r.update(recompiledBytecode="0x60026002"))
    reject("size mismatch", lambda r: r.update(recompiledBytecode="0x6000"))
    renamed = copy.deepcopy(base)
    renamed["runtimeBytecode"]["immutableReferences"] = {"2": [{"start": 1, "length": 1}]}
    require(compare(renamed, observed) == "IMMUTABLE_RANGE_RECONCILED",
            "Renamed immutable group mismatch")
    # Two appearances of the same immutable must stay in one group.
    repeated = copy.deepcopy(base)
    repeated["runtimeBytecode"].update(
        onchainBytecode="0x60016001", recompiledBytecode="0x60006000",
        immutableReferences={"2": [{"start": 1, "length": 1}, {"start": 3, "length": 1}]},
        transformations=[{"id": "1", "offset": offset, "reason": "immutable", "type": "replace"}
                         for offset in (1, 3)])
    require(compare(repeated, bytes.fromhex("60016001")) == "IMMUTABLE_RANGE_RECONCILED",
            "Repeated immutable group mismatch")
    reject("uncovered reference", lambda r: r["immutableReferences"]["1"].append(
        {"start": 3, "length": 1}))
    reject("unused transformation value", lambda r: r["transformationValues"]["immutables"].update(
        {"2": "0x02"}))
    reject("overlapping compiler references", lambda r: r["immutableReferences"].update(
        {"2": [{"start": 1, "length": 1}]}))
    split = copy.deepcopy(repeated)
    split["runtimeBytecode"]["transformations"][1]["id"] = "3"
    split["runtimeBytecode"]["transformationValues"]["immutables"]["3"] = "0x01"
    try:
        compare(split, bytes.fromhex("60016001"))
    except RuntimeError:
        pass
    else:
        raise RuntimeError("Unexpected acceptance: split immutable group")
    print("Provenance comparator synthetic cases PASS 16/16")


def aave_self_test():
    # Read-only mock with fixed response sequence and exact anchor checks.
    anchor = {"blockHash": "0x" + "01" * 32, "requireCanonical": True}
    expected = [AAVE_IMPLEMENTATION, AAVE, AAVE_ORACLE, AAVE_PROVIDER, AAVE_PROVIDER]

    def run(changed=None, malformed=False):
        index = 0

        def read(method, params):
            nonlocal index
            require(index < len(expected) and params[-1] == anchor, "Wrong read anchor")
            require(method == ("eth_getStorageAt" if index == 0 else "eth_call"),
                    "Wrong read method")
            result = addr(expected[index])
            if index == changed:
                result = (b"\\x01" + result[1:]) if malformed else bytes(32)
            index += 1
            return "0x" + result.hex()

        aave_links(anchor, read)
        require(index == len(expected), "Incomplete linkage reads")

    run()
    for index in range(len(expected)):
        try:
            run(index)
        except RuntimeError:
            pass
        else:
            raise RuntimeError("Unexpected acceptance: changed linked address")
    try:
        run(0, malformed=True)
    except RuntimeError:
        pass
    else:
        raise RuntimeError("Unexpected acceptance: noncanonical address word")
    print("Aave linkage synthetic cases PASS 7/7")


if __name__ == "__main__":
    if sys.argv[1:] == ["--self-test"]:
        self_test()
        aave_self_test()
    else:
        require(len(sys.argv) == 2 and sys.argv[1] in (
            "--read-only", "--aave-read-only", "--uniswap-read-only", "--all-read-only"),
            "Explicit read-only scope or --self-test required")
        raise SystemExit(main(sys.argv[1]))
