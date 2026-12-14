"""Create deterministic public seed inputs in a caller-selected build directory."""
import sys
from pathlib import Path

root = Path(sys.argv[1])


def word(value):
    return value.to_bytes(32, "big")


def seeds(name, values):
    directory = root / name
    directory.mkdir(parents=True, exist_ok=True)
    for index, value in enumerate(values):
        (directory / f"seed-{index:02}").write_bytes(value)


seeds("rlp", [
    b"\x80", b"\x00", b"\x7f", b"\x81\x80", b"\xc0",
    bytes.fromhex("c7c0c5c0c3c0c1c0"), b"\xb8\x38" + bytes(56),
    b"\xf8\x38" + b"\x80" * 56, bytes.fromhex("b90038"), b"\xc1\xb8",
])

# (bool, bytes, uint256), (int8, string, bytes3), and
# (bytes, (uint16,string)[], bool[2]) with one array element.
flat = word(1) + word(96) + word(256) + word(3) + b"abc" + bytes(29)
scalar = word((1 << 256) - 1) + word(96) + b"abc" + bytes(29) + word(2) + b"\xc3\xa9" + bytes(30)
aggregate = (word(128) + word(192) + word(1) + word(0) +
             word(2) + b"ab" + bytes(30) +
             word(1) + word(32) + word(42) + word(64) +
             word(1) + b"x" + bytes(31))
seeds("abi", [
    flat, scalar, aggregate, flat[:-1], aggregate[:-1],
    word(2) + flat[32:], b"\x00\x00\x08" + word(255),
    b"\x01\x00\x08" + word((1 << 256) - 128),
    b"\x06\x00\x00" + word(32) + word(2) + b"\xc0\x80" + bytes(30),
    b"\xff\xff\xff" + word(0),
])

generator_x = bytes.fromhex("79be667ef9dcbbac55a06295ce870b07029bfcdb2dce28d959f2815b16f81798")
generator_y = bytes.fromhex("483ada7726a3c4655da4fbfc0e1108a8fd17b448a68554199c47d08ffb10d4b8")
signature = generator_x * 2
seeds("core", [
    b"0x0", b"0x100", b"0x00", b"0x" + b"f" * 40, b"0x" + b"A" * 64,
    b"0x" + b"f" * 65, bytes(64), b"\xff" * 64,
    b"\x00" + signature, b"\x01" + signature,
    b"\x04" + generator_x + generator_y,
])
seeds("crypto", [
    b"abc", b"transfer(address,uint256)", bytes(135), bytes(136), bytes(137),
    signature + b"\x00", signature + b"\x01",
    word(5) + word(1) + b"\x00", bytes(65),
])
seeds("rpc", [
    b'[]', b'{"x":9007199254740993}', b'{"a":1,"\\u0061":2}',
    b'{"jsonrpc":"2.0","id":"42","result":"0x14a34"}',
    b'{"jsonrpc":"2.0","id":"42","result":[18446744073709551616,1.234567890123456789e-9]}',
    b'{"jsonrpc":"2.0","id":"42","error":{"code":-32601,"message":"Missing","data":null}}',
    b'{"jsonrpc":"2.0","id":"42","result":{"a":[1,false,null,"\\u0000"]}}',
    b'{"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"0x00ab","result":{"number":18446744073709551616}}}',
    b'{"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"0x1","result":null},"id":"42"}',
    b'{"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"0x1","result":{"a":1,"\\u0061":2}}}',
    b'{"jsonrpc":"2.0","id":"18446744073709551615","result":null}',
    b'{"jsonrpc":"2.0","id":"18446744073709551616","result":null}',
    b'{"jsonrpc":"2.0","id":42,"result":null}',
    b'{"jsonrpc":"2.0","id":"42","result":null,"error":null}',
    b'[' * 32 + b'0' + b']' * 32,
])
# Independent public OBEC v1 fixtures, matching the documented field widths.
checkpoint_header = b"OBEC" + bytes([1]) + word(1) + word(42)
block_one = (10).to_bytes(8, "big") + word(11) + word(9) + bytes(2)
block_two = ((11).to_bytes(8, "big") + word(12) + word(11) + bytes([0, 1])
             + word(31) + (7).to_bytes(8, "big"))
checkpoint = checkpoint_header + bytes([2]) + block_one + block_two
seeds("events", [
    checkpoint_header + bytes([1]) + block_one,
    checkpoint,
    checkpoint[:-1],
    checkpoint + bytes(1),
    checkpoint_header + bytes([0]),
    checkpoint_header + bytes([1]) + block_one[:-1],
])
# Synthetic public-reference records, never actual credentials or signed data.
seeds("reference", [
    b'{"vaults":[]}', b'{"tokens":[]}', b'{"prospectuses":[]}',
    b'{"vaults":[{"vaultId":"11111111-2222-4333-8444-555555555555","network":"base","name":"Fixture","provider":"upshift","withdrawalMode":"queued","vaultAddress":"0x0000000000000000000000000000000000000022","asset":{"address":"0x0000000000000000000000000000000000000011","symbol":"ASSET","decimals":6},"share":{"address":"0x0000000000000000000000000000000000000022","symbol":"SHARE","decimals":18},"metrics":{"tvlUsd":"9007199254740993.123456"},"incentives":{"available":false,"stale":true,"campaigns":[]}}]}',
    b'{"tokens":[{"contract_address":"0x00000000000000000000000000000000000000ab","symbol":"FIX","name":"Fixture Token","decimals":6,"total_supply":9007199254740993.123456}]}',
    b'{"prospectuses":[{"ticker":"FIX","documents":[{"type":"primary","approval_date":"2024-02-29","url":"https://www.adgm.com/globalassets/market-disclosure/content/prospectus/fixture.pdf"}]}]}',
    b'{"token":"synthetic-token","action":"fixture_action","wallet":"0x0000000000000000000000000000000000000033"}',
    b'{"identityHash":"0x' + b'1' * 64 + b'","expiration":1723497600,"signature":"0x' + b'0' * 130 + b'"}',
])
# Public Unicode normalization and SDK name/label boundaries.
seeds("ensip15", [
    b"", b"base.eth", b"BASE.ETH", b"e\xcc\x81.base.eth",
    "é.base.eth".encode(), "猫.base.eth".encode(), "😀.base.eth".encode(),
    "👩‍💻.eth".encode(), "가.eth".encode(), "가.eth".encode(),
    b"\xc0\x80", b"\xed\xa0\x80", b"\xf4\x90\x80\x80",
    b"a..eth", b".eth", b"eth.", b"a" * 63, b"a" * 64,
    b".".join([b"a" * 63] * 4), b"a" * 256,
])
print(f"Seed corpora ready under {root}")
