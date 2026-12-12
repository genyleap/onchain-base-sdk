"""Opt-in integration: own a disposable network-disabled Anvil and forward SDK reads."""

import json
import os
import selectors
import sqlite3
import subprocess
import sys
import time
import tempfile
from contextlib import closing
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "support"))
from isolated_evm import rpc, require, block, with_node

CONTRACT = "0x0000000000000000000000000000000000001234"
READ_METHODS = {"eth_chainId", "eth_getBlockByHash", "eth_getLogs", "eth_getBlockByNumber"}
LIMIT = 4 * 1024 * 1024


def emit(name, sender, data):
    tx = rpc(name, "eth_sendTransaction", [{"from": sender, "to": CONTRACT,
                                            "gas": "0x10000", "data": data}])
    rpc(name, "evm_mine", [])
    receipt = rpc(name, "eth_getTransactionReceipt", [tx])
    require(receipt["status"] == "0x1" and len(receipt["logs"]) == 1,
            "Expected actual EVM log from successful transaction")
    require(receipt["logs"][0]["address"].lower() == CONTRACT, "Wrong log emitter")
    return receipt


def subscribe_and_emit(name, sender, data):
    # Cast owns a real plain-WebSocket connection inside the isolated node namespace.
    # The container-local timeout terminates the subscriber, not just its host-side pipe.
    command = ["docker", "exec", "-t", name, "timeout", "-k", "1s", "8s", "cast", "logs",
               "--subscribe", "--address", CONTRACT,
               "--rpc-url", "ws://127.0.0.1:8545", "--no-proxy", "--rpc-timeout", "4",
               "--color", "never"]
    with subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                          text=True) as subscriber:
        try:
            # The actual matching live event is required; startup timing alone is not evidence.
            time.sleep(1.0)
            if subscriber.poll() is not None:
                output, errors = subscriber.communicate(timeout=5)
                raise RuntimeError(f"Subscriber exited before mining: {subscriber.returncode}: {output!r} {errors!r}")
            receipt = emit(name, sender, data)
            output, errors = subscriber.communicate(timeout=10)
            require(subscriber.returncode == 124,
                    f"Expected timed WebSocket client termination: {subscriber.returncode}: {errors}")
            require(receipt["transactionHash"].lower() in output.lower()
                    and receipt["blockHash"].lower() in output.lower(),
                    f"Missing matching subscription log: {output!r} {errors!r}")
            print(f"WebSocket subscription observed {receipt['transactionHash']}; client terminated")
            return receipt
        finally:
            if subscriber.poll() is None:
                subscriber.kill()
                subscriber.communicate(timeout=5)


def raw_hash(value):
    result = bytes.fromhex(value.removeprefix("0x"))
    require(len(result) == 32, "Invalid reference hash")
    return result


def reference_checkpoint(anchor, entries):
    # Independent exact v1 encoding for the bounded, two-block fixture.
    result = b"OBEC" + bytes([1]) + (31337).to_bytes(32, "big") + raw_hash(anchor["hash"])
    result += bytes([len(entries)])
    for header, logs in entries:
        result += int(header["number"], 16).to_bytes(8, "big")
        result += raw_hash(header["hash"]) + raw_hash(header["parentHash"])
        result += len(logs).to_bytes(2, "big")
        for log in logs:
            result += raw_hash(log["transactionHash"])
            result += int(log["logIndex"], 16).to_bytes(8, "big")
    return result


def effects(entries):
    return [(raw_hash(header["hash"]), raw_hash(log["transactionHash"]),
             int(log["logIndex"], 16))
            for header, logs in entries for log in logs]


class DurableFixture:
    """Single-stream disposable store; fresh SQLite connection per operation."""

    def __init__(self, path, anchor, original, original_header):
        self.path = path
        self.anchor = anchor
        self.initial = [(anchor, [])]
        self.old = self.initial + [(original_header, original["logs"])]
        self.new = None
        self.phase = 0
        self.loads = 0

    def connect(self):
        db = sqlite3.connect(self.path, timeout=2)
        try:
            require(db.execute("PRAGMA journal_mode=DELETE").fetchone() == ("delete",),
                    "Wrong SQLite journal mode")
            db.execute("PRAGMA synchronous=FULL")
            require(db.execute("PRAGMA synchronous").fetchone() == (2,),
                    "Wrong SQLite synchronous mode")
            return db
        except BaseException:
            db.close()
            raise

    def check(self, db, entries):
        expected = reference_checkpoint(self.anchor, entries)
        require(db.execute("SELECT data FROM checkpoint WHERE id=1").fetchone() == (expected,),
                "Durable checkpoint differs from node reference")
        require(db.execute("SELECT block,tx,idx FROM effects").fetchall() == effects(entries),
                "Durable effects differ from node reference")
        require(db.execute("PRAGMA integrity_check").fetchone() == ("ok",),
                "SQLite integrity failure")
        return expected

    def initialize(self, value):
        require(self.phase == 0 and not self.path.exists(), "Unexpected store initialization")
        require(bytes.fromhex(value) == reference_checkpoint(self.anchor, self.initial),
                "Initial SDK checkpoint differs")
        with closing(self.connect()) as db, db:
            db.execute("CREATE TABLE checkpoint(id INTEGER PRIMARY KEY CHECK(id=1), data BLOB NOT NULL)")
            db.execute("CREATE TABLE effects(block BLOB,tx BLOB,idx INTEGER,PRIMARY KEY(block,tx,idx))")
            db.execute("INSERT INTO checkpoint VALUES(1,?)", (bytes.fromhex(value),))
            self.check(db, self.initial)
        self.phase = 1
        return "OK"

    def commit(self, verb, before, after):
        transitions = {
            1: ("ADVANCE", self.initial, self.old),
            2: ("ROLLBACK", self.old, self.initial),
            3: ("ROLLBACK", self.initial, self.initial),
            4: ("ADVANCE", self.initial, self.new),
        }
        require(self.phase in transitions, "Unexpected commit or duplicate write")
        expected_verb, prior, next_entries = transitions[self.phase]
        require(next_entries is not None and verb == expected_verb, "Unexpected transition")
        require(bytes.fromhex(before) == reference_checkpoint(self.anchor, prior)
                and bytes.fromhex(after) == reference_checkpoint(self.anchor, next_entries),
                "SDK transition differs from independently observed node state")
        with closing(self.connect()) as db, db:
            db.execute("BEGIN IMMEDIATE")
            self.check(db, prior)
            for row in reversed(effects(prior)):
                if row not in effects(next_entries):
                    require(db.execute("DELETE FROM effects WHERE block=? AND tx=? AND idx=?", row)
                            .rowcount == 1, "Missing rollback effect")
            for row in effects(next_entries):
                if row not in effects(prior):
                    db.execute("INSERT INTO effects VALUES(?,?,?)", row)
            require(db.execute("UPDATE checkpoint SET data=? WHERE id=1 AND data=?",
                               (bytes.fromhex(after), bytes.fromhex(before))).rowcount == 1,
                    "Checkpoint CAS failed")
            self.check(db, next_entries)
        self.phase += 1
        # Commit succeeded, but the SDK must treat the lost acknowledgement as unknown.
        return "UNKNOWN" if self.phase == 3 else "OK"

    def load(self):
        states = {2: self.old, 3: self.initial, 5: self.new}
        require(self.phase in states, "Unexpected durable reload")
        with closing(self.connect()) as db:
            result = self.check(db, states[self.phase])
        self.loads += 1
        return result.hex()


def serve(name, executable, database):
    for attempt in range(20):
        try:
            if rpc(name, "eth_chainId", []) == "0x7a69":
                break
        except (subprocess.SubprocessError, ValueError):
            if attempt == 19:
                raise
            time.sleep(0.1)
    else:
        raise RuntimeError("Unexpected chain")
    # Test-only LOG0 with empty memory payload; no Solidity/compiler dependency.
    rpc(name, "anvil_setCode", [CONTRACT, "0x60006000a000"])
    rpc(name, "evm_mine", [])
    anchor = block(name, "latest")
    snapshot = rpc(name, "evm_snapshot", [])
    accounts = rpc(name, "eth_accounts", [])
    original = subscribe_and_emit(name, accounts[0], "0x01")
    require(original["blockNumber"] == "0x2", "Unexpected first event height")
    store = DurableFixture(database, anchor, original, block(name, original["blockNumber"]))
    dropped = False
    drop_next = False
    replaced = False
    count = 0
    certificate = database.with_name("loopback.pem")
    with subprocess.Popen([executable, str(certificate)], stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE) as child:
        try:
            with selectors.DefaultSelector() as selector:
                selector.register(child.stdout, selectors.EVENT_READ)
                buffer = bytearray()
                deadline = time.monotonic() + 90
                while True:
                    left = deadline - time.monotonic()
                    if left <= 0 or not selector.select(left):
                        raise TimeoutError("SDK fixture deadline")
                    data = os.read(child.stdout.fileno(), 65536)
                    if not data:
                        require(not buffer, "Truncated fixture request")
                        break
                    buffer.extend(data)
                    require(len(buffer) <= LIMIT, "Oversized fixture request")
                    while b"\n" in buffer:
                        line, _, tail = buffer.partition(b"\n")
                        buffer = bytearray(tail)
                        text = line.decode("utf-8")
                        if text == "ANCHOR":
                            answer = anchor["hash"]
                        elif text == "ORIGINAL":
                            answer = original["blockHash"]
                        elif text.startswith("INIT "):
                            answer = store.initialize(text.split(" ")[1])
                        elif text.startswith(("ADVANCE ", "ROLLBACK ")):
                            answer = store.commit(*text.split(" "))
                        elif text == "LOAD":
                            answer = store.load()
                        elif text == "DROP":
                            require(not dropped and not drop_next, "Unexpected repeated drop")
                            drop_next = True
                            answer = "OK"
                        elif text == "REPLACE":
                            require(dropped and not replaced, "Unexpected replacement")
                            require(rpc(name, "evm_revert", [snapshot]) is True, "Revert failed")
                            require(rpc(name, "eth_getTransactionReceipt",
                                        [original["transactionHash"]]) is None,
                                    "Old receipt survived revert")
                            rpc(name, "evm_increaseTime", [60])
                            replacement = subscribe_and_emit(name, accounts[0], "0x02")
                            require(replacement["blockNumber"] == original["blockNumber"]
                                    and replacement["blockHash"] != original["blockHash"],
                                    "Replacement branch must differ at same height")
                            store.new = store.initial + [(block(name, replacement["blockNumber"]),
                                                          replacement["logs"])]
                            answer = replacement["blockHash"]
                            replaced = True
                        else:
                            request = json.loads(text)
                            require(request["jsonrpc"] == "2.0" and
                                    request["method"] in READ_METHODS and
                                    isinstance(request["id"], str) and
                                    isinstance(request["params"], list),
                                    "Unexpected SDK request")
                            result = json.loads(subprocess.run(
                                ["docker", "exec", name, "cast", "rpc", "--no-proxy",
                                 "--rpc-timeout", "5", "--rpc-url", "ws://127.0.0.1:8545",
                                 "--raw", request["method"],
                                 json.dumps(request["params"], separators=(",", ":"))],
                                check=True, capture_output=True, text=True, timeout=10).stdout)
                            count += 1
                            if drop_next:
                                require(request["method"] == "eth_chainId", "Wrong drop stage")
                                answer = "DISCONNECTED"
                                drop_next = False
                                dropped = True
                            else:
                                answer = json.dumps({"jsonrpc": "2.0", "id": request["id"],
                                                     "result": result}, separators=(",", ":"))
                        payload = (answer + "\n").encode()
                        require(len(payload) <= LIMIT, "Oversized RPC response")
                        child.stdin.write(payload)
                        child.stdin.flush()
            code = child.wait(timeout=5)
            require(code == 0, f"SDK fixture failed: exit={code}, phase={store.phase}, loads={store.loads}, reads={count}")
            require(dropped and replaced and count == 17, "Incomplete real RPC sequence")
            require(store.phase == 5 and store.loads == 3, "Incomplete durable recovery")
            print(f"isolated EVM: {count} actual WebSocket RPC reads through SDK WSS, "
                  "one abrupt SDK peer TCP close, one replacement; "
                  "four atomic commits, three SQLite reloads, one lost commit acknowledgement")
        finally:
            if child.poll() is None:
                child.kill()
                child.wait(timeout=5)


def main():
    with tempfile.TemporaryDirectory(prefix="onchain-evm-effects-") as directory:
        database = Path(directory) / "effects.sqlite"
        with_node("onchain-sdk-events-", lambda name: serve(name, sys.argv[1], database))


if __name__ == "__main__":
    main()
