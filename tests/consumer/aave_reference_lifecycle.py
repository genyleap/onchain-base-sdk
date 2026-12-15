#!/usr/bin/env python3
"""Opt-in isolated Aave V3 reference-artifact lending lifecycle.

No package installation or executable dependency is introduced. The publisher's
versioned tarball is read as data, checked against a pinned digest, and only
contract JSON artifacts are loaded. Every transaction runs on the existing
network-disabled synthetic Base Sepolia EVM.
"""
from __future__ import annotations

import base64
import copy
import hashlib
import io
import json
import sys
import tarfile
import urllib.request

from defi_reference_probe import addr, data, decoded, hexdata, keccak256, raw, sdk, word, words, ZERO
from isolated_evm import require, rpc, with_node

PACKAGE = "https://registry.npmjs.org/@aave/core-v3/-/core-v3-1.19.3.tgz"
INTEGRITY = "Xr7+VcoU5b4mPwM4IUCnskw3lciwrnL4Xloyad8GOddYeixnri2lZYobNmErm1LwE50vqjI0O+9QGNKY2TDkeQ=="
MAX_PACKAGE = 20 * 1024 * 1024
MAX_ARTIFACT = 4 * 1024 * 1024
UNIT = 10**18
BASE = 10**8
WAD = 10**18
RAY = 10**27
MAX_UINT = (1 << 256) - 1


def artifacts():
    with urllib.request.urlopen(PACKAGE, timeout=30) as response:
        require(response.geturl() == PACKAGE, "Unexpected artifact redirect")
        content = response.read(MAX_PACKAGE + 1)
    require(len(content) <= MAX_PACKAGE, "Oversized package")
    require(base64.b64encode(hashlib.sha512(content).digest()).decode() == INTEGRITY,
            "Aave package integrity mismatch")
    result = {}
    with tarfile.open(fileobj=io.BytesIO(content), mode="r:gz") as archive:
        for entry in archive:
            if not (entry.isfile() and entry.name.startswith("package/artifacts/contracts/")
                    and entry.name.endswith(".json") and not entry.name.endswith(".dbg.json")):
                continue
            require(entry.size <= MAX_ARTIFACT, "Oversized artifact")
            artifact = json.load(archive.extractfile(entry))
            if artifact.get("_format") == "hh-sol-artifact-1":
                key = (artifact["sourceName"], artifact["contractName"])
                require(key not in result, "Duplicate artifact identity")
                result[key] = artifact
    print("Aave reference package SHA-512 verified", flush=True)
    return result


def dynamic(value):
    return word(len(value)) + value + bytes((-len(value)) % 32)


def tuple_wire(*fields):
    # Fields are either one static ABI word or an explicit dynamic encoding.
    size = 32 * len(fields)
    head, tail = [], bytearray()
    for field in fields:
        if isinstance(field, tuple):
            (payload,) = field
            head.append(word(size + len(tail)))
            tail.extend(payload)
        else:
            require(len(field) == 32, "Expected one static word")
            head.append(field)
    return b"".join(head) + tail


def string(value):
    return (dynamic(value.encode("ascii")),)


def address_array(*values):
    return (word(len(values)) + b"".join(addr(v) for v in values),)


def check_lending_trace(trace, transaction, receipt, allowed, implementation):
    """Bounded call-tree check for the deployed historical synthetic fixture."""
    require(trace["type"] == "CALL" and
            trace["from"].lower() == transaction["from"].lower() and
            trace["to"].lower() == transaction["to"].lower() and
            trace["input"] == transaction["input"] and
            int(trace["gasUsed"], 16) == int(receipt["gasUsed"], 16) and
            int(transaction["value"], 16) == 0 and receipt["status"] == "0x1",
            "Lending trace root mismatch")
    children = trace.get("calls", [])
    require(isinstance(children, list) and len(children) == 1 and
            children[0]["type"] == "DELEGATECALL" and
            children[0]["to"].lower() == implementation and
            children[0]["input"] == transaction["input"],
            "Unexpected pool proxy implementation call")
    stack = [(trace, None, 0)]
    count = 0
    while stack:
        frame, context, depth = stack.pop()
        count += 1
        require(count <= 256 and depth <= 32, "Lending trace outside fixture bounds")
        target = frame["to"].lower()
        kind = frame["type"]
        require(target in allowed and kind in ("CALL", "STATICCALL", "DELEGATECALL") and
                not frame.get("error") and not frame.get("revertReason") and
                int(frame.get("value", "0x0"), 16) == 0 and
                0 <= int(frame["gasUsed"], 16) <= int(frame["gas"], 16),
                "Unexpected lending trace frame")
        if context is not None:
            require(frame["from"].lower() == context, "Lending trace caller mismatch")
        execution_context = context if kind == "DELEGATECALL" else target
        nested = frame.get("calls", [])
        require(isinstance(nested, list) and len(nested) <= 256, "Lending trace child shape")
        stack.extend((child, execution_context, depth + 1) for child in reversed(nested))
    return count


def trace_self_test():
    owner, proxy, implementation, token = ("0x" + x * 20 for x in ("11", "22", "33", "44"))
    tx = {"from": owner, "to": proxy, "input": "0x12345678", "value": "0x0"}
    receipt = {"gasUsed": "0x100", "status": "0x1"}
    leaf = {"from": proxy, "to": token, "type": "CALL", "input": "0x",
            "gas": "0x80", "gasUsed": "0x10", "value": "0x0"}
    delegate = {"from": proxy, "to": implementation, "type": "DELEGATECALL",
                "input": tx["input"], "gas": "0x100", "gasUsed": "0x80", "calls": [leaf]}
    trace = {**tx, "type": "CALL", "gas": "0x200", "gasUsed": "0x100", "calls": [delegate]}
    allowed = {proxy, implementation, token}
    require(check_lending_trace(trace, tx, receipt, allowed, implementation) == 3,
            "Synthetic lending trace mismatch")
    for field, value in (("to", owner), ("from", implementation), ("type", "CREATE"),
                         ("gasUsed", "0x81"), ("error", "reverted"), ("value", "0x1")):
        changed = copy.deepcopy(trace)
        changed["calls"][0]["calls"][0][field] = value
        try:
            check_lending_trace(changed, tx, receipt, allowed, implementation)
        except RuntimeError:
            pass
        else:
            raise RuntimeError(f"Unexpected trace acceptance: {field}")
    for field, value in (("to", token), ("input", "0x"), ("type", "CALL")):
        changed = copy.deepcopy(trace)
        changed["calls"][0][field] = value
        try:
            check_lending_trace(changed, tx, receipt, allowed, implementation)
        except RuntimeError:
            pass
        else:
            raise RuntimeError(f"Unexpected proxy trace acceptance: {field}")
    print("Lending trace synthetic cases PASS 10/10", flush=True)


def lifecycle(executable, compiled):
    def execute(name):
        def check_chain():
            require(rpc(name, "eth_chainId", []) == "0x14a34", "Wrong isolated chain")

        check_chain()
        owner, lender = rpc(name, "eth_accounts", [])

        def transact(to, wire, label, sender=owner):
            check_chain()
            tx = {"from": sender, "data": wire, "gas": "0x1000000"}
            if to is not None:
                tx["to"] = to
            try:
                rpc(name, "eth_call", [tx, "latest"])
                txid = rpc(name, "eth_sendTransaction", [tx])
            except Exception as error:
                raise RuntimeError(f"{label} preflight/submission failed: "
                                   f"{getattr(error, 'stderr', '')}") from error
            rpc(name, "evm_mine", [])
            receipt = rpc(name, "eth_getTransactionReceipt", [txid])
            require(receipt["status"] == "0x1", f"{label} reverted")
            print(label, "gas", int(receipt["gasUsed"], 16), flush=True)
            return receipt

        def call(to, signature, arguments=b""):
            return rpc(name, "eth_call", [{"to": to, "data": data(signature, arguments)},
                                          "latest"])

        def send(to, signature, arguments=b"", *, sender=owner):
            return transact(to, data(signature, arguments), signature, sender)

        def read_address(to, signature, arguments=b""):
            result = raw(call(to, signature, arguments))
            require(len(result) == 32 and result[:12] == bytes(12), "Address shape")
            value = hexdata(result[12:])
            require(value != ZERO, "Zero contract address")
            return value

        def artifact(contract):
            matches = [value for key, value in compiled.items() if key[1] == contract
                       and value.get("bytecode") not in ("", "0x")]
            require(len(matches) == 1, f"Ambiguous deployable artifact: {contract}")
            return matches[0]

        libraries = {}
        fixture_contracts = set()

        def deploy(artifact, arguments=b""):
            wire = artifact["bytecode"][2:]
            for path, contracts in artifact["linkReferences"].items():
                for lib, locations in contracts.items():
                    identity = (path, lib)
                    if identity not in libraries:
                        libraries[identity] = deploy(compiled[identity])
                    address = libraries[identity][2:]
                    for location in locations:
                        require(location["length"] == 20, "Invalid library width")
                        start = location["start"] * 2
                        require(wire[start:start+40].startswith("__$"), "Invalid link placeholder")
                        wire = wire[:start] + address + wire[start+40:]
            payload = bytes.fromhex(wire) + arguments
            receipt = transact(None, hexdata(payload), "deploy " + artifact["contractName"])
            result = receipt["contractAddress"]
            require(result and rpc(name, "eth_getCode", [result, "latest"]) != "0x",
                    "Missing deployed contract")
            fixture_contracts.add(result.lower())
            return result

        def build(contract, arguments=b""):
            return deploy(artifact(contract), arguments)

        provider = build("PoolAddressesProvider", tuple_wire(string("Isolated SDK"), addr(owner)))
        send(provider, "setACLAdmin(address)", addr(owner))
        acl = build("ACLManager", addr(provider))
        send(provider, "setACLManager(address)", addr(acl))
        send(acl, "addPoolAdmin(address)", addr(owner))
        pool_impl = build("Pool", addr(provider))
        send(provider, "setPoolImpl(address)", addr(pool_impl))
        pool = read_address(provider, "getPool()")
        configurator_impl = build("PoolConfigurator")
        send(provider, "setPoolConfiguratorImpl(address)", addr(configurator_impl))
        config = read_address(provider, "getPoolConfigurator()")
        data_provider = build("AaveProtocolDataProvider", addr(provider))
        send(provider, "setPoolDataProvider(address)", addr(data_provider))

        collateral = build("MintableERC20", tuple_wire(string("Collateral"), string("COL"), word(18)))
        debt = build("MintableERC20", tuple_wire(string("Debt Asset"), string("DEBT"), word(18)))
        aggregator = build("MockAggregator", word(BASE))
        oracle = build("AaveOracle", tuple_wire(addr(provider), address_array(collateral, debt),
                       address_array(aggregator, aggregator), addr(ZERO), addr(ZERO), word(BASE)))
        send(provider, "setPriceOracle(address)", addr(oracle))
        require(read_address(provider, "getPriceOracle()") == oracle, "Oracle identity mismatch")
        for token in (collateral, debt):
            require(words(call(oracle, "getAssetPrice(address)", addr(token))) == [BASE],
                    "Independent oracle price mismatch")

        a_token = build("AToken", addr(pool))
        stable = build("StableDebtToken", addr(pool))
        variable = build("VariableDebtToken", addr(pool))
        # Zero rates isolate principal accounting; this is not production economics.
        strategy = build("DefaultReserveInterestRateStrategy",
                         addr(provider) + word(RAY * 8 // 10) + word(0) * 7 + word(RAY * 2 // 10))

        def init_reserve(asset, ticker):
            entry = tuple_wire(addr(a_token), addr(stable), addr(variable), word(18),
                               addr(strategy), addr(asset), addr(owner), addr(ZERO),
                               string("a" + ticker), string("a" + ticker),
                               string("v" + ticker), string("v" + ticker),
                               string("s" + ticker), string("s" + ticker), (dynamic(b""),))
            arguments = word(32) + word(1) + word(32) + entry
            send(config, "initReserves((address,address,address,uint8,address,address,address,"
                 "address,string,string,string,string,string,string,bytes)[])", arguments)
            send(config, "configureReserveAsCollateral(address,uint256,uint256,uint256)",
                 addr(asset) + word(7500) + word(8000) + word(10500))
            send(config, "setReserveBorrowing(address,bool)", addr(asset) + word(1))
            result = raw(call(data_provider, "getReserveTokensAddresses(address)", addr(asset)))
            require(len(result) == 96, "Reserve token identities")
            return tuple(hexdata(result[i+12:i+32]) for i in (0, 32, 64))

        collateral_tokens = init_reserve(collateral, "COL")
        debt_tokens = init_reserve(debt, "DEBT")
        collateral_a, _, _ = collateral_tokens
        debt_a, _, debt_v = debt_tokens
        fixture_contracts.update(address.lower() for address in
                                 (pool, config, *collateral_tokens, *debt_tokens))
        require(all(token != ZERO for token in (collateral_a, debt_a, debt_v)),
                "Missing reserve token")
        for token, account in ((collateral, owner), (debt, lender)):
            send(token, "mint(address,uint256)", addr(account) + word(1000*UNIT))
            send(token, "approve(address,uint256)", addr(pool) + word(1000*UNIT), sender=account)

        def balance(token, account):
            result = words(call(token, "balanceOf(address)", addr(account)))
            require(len(result) == 1, "Balance shape")
            return result[0]

        def account(account_id):
            prepared = sdk(executable, "aave", pool, account_id)
            require(prepared == data("getUserAccountData(address)", addr(account_id)),
                    "Account data ABI")
            result = rpc(name, "eth_call", [{"to": pool, "data": prepared}, "latest"])
            values = words(result)
            require(len(values) == 6, "Account data shape")
            decoded(executable, "aave", result, values)
            return values

        def operation(mode, token, user, amount, signature, arguments,
                      expected_risk=None, asset_limits=()):
            prepared = sdk(executable, mode, pool, token, user, amount)
            require(prepared == data(signature, arguments), f"{mode} ABI mismatch")
            if expected_risk is None:
                transact(pool, prepared, mode, sender=user)
                return
            # Retrospective qualification, not a real-world preflight approval.
            require(user == owner and len(asset_limits) == 2, "Review fixture scope")
            risk_before = account(user)
            balances = [balance(asset, user) for asset, _, _ in asset_limits]
            header = rpc(name, "eth_getBlockByNumber", ["latest", False])
            nonce = int(rpc(name, "eth_getTransactionCount", [user, "latest"]), 16)
            native_before = int(rpc(name, "eth_getBalance", [user, "latest"]), 16)
            require(rpc(name, "eth_getBlockByNumber", ["latest", False])["hash"] ==
                    header["hash"], "Pre-execution anchor changed")
            receipt = transact(pool, prepared, mode, sender=user)
            actual = rpc(name, "eth_getTransactionByHash", [receipt["transactionHash"]])
            mined = rpc(name, "eth_getBlockByNumber", [receipt["blockNumber"], False])
            require(mined["parentHash"] == header["hash"] and
                    mined["hash"] == receipt["blockHash"] == actual["blockHash"] and
                    actual["hash"] == receipt["transactionHash"] and
                    actual["from"].lower() == user.lower() and
                    actual["to"].lower() == pool.lower() and actual["input"] == prepared and
                    int(actual["nonce"], 16) == nonce and int(actual["value"], 16) == 0 and
                    actual["type"] == "0x2" and not actual["accessList"],
                    "Transaction/receipt anchor mismatch")
            gas, price = int(receipt["gasUsed"], 16), int(receipt["effectiveGasPrice"], 16)
            gas_limit = int(actual["gas"], 16)
            priority = int(actual["maxPriorityFeePerGas"], 16)
            max_fee = int(actual["maxFeePerGas"], 16)
            require(price == min(max_fee, int(mined["baseFeePerGas"], 16) + priority) and
                    0 < gas <= gas_limit, "Independent type-2 fee mismatch")
            native_after = int(rpc(name, "eth_getBalance", [user, "latest"]), 16)
            require(native_before - native_after == gas * price, "Native gas debit mismatch")
            trace = rpc(name, "debug_traceTransaction",
                        [receipt["transactionHash"], {"tracer": "callTracer"}])
            frames = check_lending_trace(trace, actual, receipt, fixture_contracts, pool_impl.lower())
            print(mode, "bounded nested trace PASS", frames, "frames", flush=True)
            risk_after = account(user)
            transfer = hexdata(keccak256(b"Transfer(address,address,uint256)"))
            user_word = hexdata(addr(user))
            gross = {asset.lower(): [0, 0] for asset, _, _ in asset_limits}
            for entry in receipt["logs"]:
                topics = entry["topics"]
                if not topics or topics[0] != transfer:
                    continue
                require(len(topics) == 3 and len(raw(entry["data"])) == 32,
                        "Unexpected Transfer event shape")
                if user_word not in topics[1:]:
                    continue
                asset = entry["address"].lower()
                require(asset in gross, "Unreviewed owner asset")
                amount_word = words(entry["data"])[0]
                if topics[1] == user_word:
                    gross[asset][0] += amount_word
                if topics[2] == user_word:
                    gross[asset][1] += amount_word
            arguments = []
            for (asset, maximum_debit, minimum_credit), before in zip(asset_limits, balances):
                debit, credit = gross[asset.lower()]
                require(debit == maximum_debit and credit == minimum_credit and
                        balance(asset, user) == before + credit - debit,
                        "Independent gross effect/balance mismatch")
                arguments.extend((asset, maximum_debit, minimum_credit, debit, credit))
            project = lambda state: (state[0], state[1], state[5])
            result = sdk(executable, "lending-review", pool, user, oracle, header["hash"],
                         int(header["number"], 16), int(header["timestamp"], 16), nonce,
                         gas_limit, priority, max_fee, gas, price, native_before,
                         gas_limit * max_fee, prepared, *project(risk_before),
                         *project(risk_after), *expected_risk, *arguments)
            require(result == f"{gas * price} {gas_limit * max_fee}", "SDK fee composition")
            require(rpc(name, "eth_getBlockByNumber", ["latest", False])["hash"] ==
                    mined["hash"], "Post-execution anchor changed")
            print(mode, "obligation and exact L2 gas debit PASS", result, flush=True)

        supply_sig = "supply(address,uint256,address,uint16)"
        require(account(owner) == [0, 0, 0, 0, 0, MAX_UINT], "Initial borrower account")
        operation("aave-supply", debt, lender, 1000*UNIT, supply_sig,
                  addr(debt)+word(1000*UNIT)+addr(lender)+word(0))
        require(balance(debt_a, lender) == 1000*UNIT, "Lender aToken mismatch")
        operation("aave-supply", collateral, owner, 1000*UNIT, supply_sig,
                  addr(collateral)+word(1000*UNIT)+addr(owner)+word(0),
                  (1000*BASE, 0, MAX_UINT),
                  ((collateral, 1000*UNIT, 0), (collateral_a, 0, 1000*UNIT)))
        require(balance(collateral, owner) == 0 and balance(collateral_a, owner) == 1000*UNIT,
                "Supply effects")
        supplied = account(owner)
        require(supplied == [1000*BASE, 0, 750*BASE, 8000, 7500, MAX_UINT], "Collateral projection")
        operation("aave-borrow", debt, owner, 100*UNIT, "borrow(address,uint256,uint256,uint16,address)",
                  addr(debt)+word(100*UNIT)+word(2)+word(0)+addr(owner),
                  (1000*BASE, 100*BASE, 8*WAD),
                  ((debt, 0, 100*UNIT), (debt_v, 0, 100*UNIT)))
        borrowed = account(owner)
        require(borrowed == [1000*BASE, 100*BASE, 650*BASE, 8000, 7500, 8*WAD],
                "Debt/health projection")
        require(balance(debt, owner) == 100*UNIT and balance(debt_v, owner) == 100*UNIT,
                "Borrow effects")

        send(debt, "approve(address,uint256)", addr(pool)+word(100*UNIT))
        operation("aave-repay", debt, owner, 100*UNIT, "repay(address,uint256,uint256,address)",
                  addr(debt)+word(100*UNIT)+word(2)+addr(owner),
                  (1000*BASE, 0, MAX_UINT),
                  ((debt, 100*UNIT, 0), (debt_v, 100*UNIT, 0)))
        require(account(owner) == supplied and balance(debt_v, owner) == 0
                and balance(debt, owner) == 0, "Repayment effects")
        operation("aave-withdraw", collateral, owner, 1000*UNIT, "withdraw(address,uint256,address)",
                  addr(collateral)+word(1000*UNIT)+addr(owner),
                  (0, 0, MAX_UINT),
                  ((collateral, 0, 1000*UNIT), (collateral_a, 1000*UNIT, 0)))
        require(account(owner) == [0, 0, 0, 0, 0, MAX_UINT]
                and balance(collateral_a, owner) == 0
                and balance(collateral, owner) == 1000*UNIT, "Withdrawal effects")
        print("Isolated Aave V3 reference lending lifecycle PASS", flush=True)

    with_node("onchain-aave-reference-", execute, accounts=2, chain_id=84532)


if __name__ == "__main__":
    require(len(sys.argv) == 3 and sys.argv[1] == "--isolated",
            "Explicit opt-in required: --isolated executable")
    trace_self_test()
    lifecycle(sys.argv[2], artifacts())
