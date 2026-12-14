"""Test-only pinned, network-disabled EVM lifecycle and RPC helpers."""

import json
import subprocess
import uuid

IMAGE = ("ghcr.io/foundry-rs/foundry@sha256:"
         "8347b728d5d393dac1c018691b36f506d23b9dcd78341d40ea0fcb11c3a19cdd")
ENDPOINT = "http://127.0.0.1:8545"

def command(*args):
    return subprocess.run(args, check=True, capture_output=True, text=True, timeout=10).stdout


def rpc(name, method, params):
    return json.loads(command("docker", "exec", name, "cast", "rpc", "--no-proxy",
                              "--rpc-timeout", "5", "--rpc-url", ENDPOINT,
                              "--raw", method, json.dumps(params, separators=(",", ":"))))


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def block(name, number):
    return rpc(name, "eth_getBlockByNumber", [number, False])



def with_node(prefix, execute, accounts=2, *, chain_id=31337, historical_x402=False,
              historical_siwe=False):
    require(chain_id in (31337, 84532, 8453), "Unsupported isolated test chain")
    require(chain_id != 8453 or accounts == 0,
            "Isolated Base mainnet identity requires zero unlocked accounts")
    require(not historical_x402 or chain_id == 84532, "Historical fixture requires isolated Base identity")
    require(not historical_siwe or (chain_id == 84532 and accounts == 0 and not historical_x402),
            "Historical SIWE fixture requires isolated Base identity without accounts")
    fixture_options = ["--hardfork", "cancun", "--timestamp", "900"] if historical_x402 else []
    if historical_siwe:
        fixture_options = ["--timestamp", "1709164850"]
    name = prefix + uuid.uuid4().hex[:12]
    command("docker", "run", "-d", "--rm", "--name", name, "--pull", "never",
            "--network", "none", "--read-only", "--cap-drop", "ALL",
            "--security-opt", "no-new-privileges", "--user", "65534:65534",
            "--tmpfs", "/tmp:rw,nosuid,nodev,noexec,size=64m", "--memory", "512m",
            "--cpus", "1", "--pids-limit", "128", "--entrypoint", "anvil", IMAGE,
            "--host", "127.0.0.1", "--port", "8545", "--chain-id", str(chain_id),
            "--accounts", str(accounts), "--no-mining", "--silent", *fixture_options)
    try:
        info = json.loads(command("docker", "inspect", name))[0]
        require(info["HostConfig"]["NetworkMode"] == "none" and
                info["HostConfig"]["ReadonlyRootfs"] and
                not info["NetworkSettings"]["Ports"] and
                info["Config"]["User"] == "65534:65534", "Isolation mismatch")
        require(rpc(name, "eth_chainId", []) == hex(chain_id), "Isolated chain identity mismatch")
        execute(name)
    finally:
        command("docker", "stop", name)
