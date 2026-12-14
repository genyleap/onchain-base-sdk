"""Generate immutable C++ tables from pinned ENSIP-15 reference data.

Developer-only reproducibility tool. No generator or reference implementation
is required to configure, compile, link, or execute the C++ normalizer.
"""
import hashlib
import json
from pathlib import Path
import sys

PINS = {
    "spec.json": "4febc8f5d285cbf80d2320fb0c1777ac25e378eb72910c34ec963d0a4e319c84",
    "nf.json": "9a9818b74d3698f97a8920b156cd672cec218b477dc6d5c342e74f4ca16ac225",
}


def load(path):
    raw = path.read_bytes()
    if hashlib.sha256(raw).hexdigest() != PINS[path.name]:
        raise ValueError(f"Unexpected input digest: {path.name}")
    return json.loads(raw)


def ranges(values):
    result = []
    for cp in sorted(values):
        if result and cp == result[-1][1] + 1:
            result[-1] = (result[-1][0], cp)
        else:
            result.append((cp, cp))
    return result


def mask(value):
    return "{" + ", ".join(f"0x{(value >> (64*i)) & ((1<<64)-1):016x}ULL" for i in range(3)) + "}"


def generate(spec, nf):
    lines = [
        "// Generated from pinned ENSIP-15 reference v1.11.1, Unicode 17.0.0.",
        "// Data: Copyright (c) 2021 Andrew Raffensperger; see ensip15-reference-license.txt.",
        "// Do not edit; regenerate using generate_tables.py.", "",
    ]

    def array(typ, name, rows):
        lines.append(f"constexpr {typ} {name}[]{{")
        lines.extend("    " + row + "," for row in rows)
        lines.extend(["};", ""])

    def sequence(name, pairs):
        values, records = [], []
        for cp, seq in sorted(pairs):
            records.append(f"{{{cp}, {len(values)}, {len(seq)}}}")
            values.extend(seq)
        array("SequenceEntry", name, records)
        array("Point", name + "Values", (", ".join(map(str, values[i:i+12]))
              for i in range(0, len(values), 12)))

    group_masks = {}
    for i, group in enumerate(spec["groups"]):
        for cp in set(group["primary"]) | set(group["secondary"]):
            group_masks[cp] = group_masks.get(cp, 0) | (1 << i)
    if len(spec["groups"]) > 192:
        raise ValueError("Group mask capacity exceeded")
    masks = []
    for cp, bits in sorted(group_masks.items()):
        if masks and cp == masks[-1][1] + 1 and bits == masks[-1][2]:
            masks[-1] = (masks[-1][0], cp, bits)
        else:
            masks.append((cp, cp, bits))
    array("GroupRange", "groupRanges", (f"{{{a}, {b}, {mask(bits)}}}" for a,b,bits in masks))
    checked = sum(1 << i for i,g in enumerate(spec["groups"]) if "cm" not in g)
    lines.extend([f"constexpr Mask checkedMarks{mask(checked)};", ""])

    decomp = dict(nf["decomp"])
    valid = set(group_masks)

    def expand(cp):
        if 0xAC00 <= cp < 0xD7A4:
            i = cp - 0xAC00
            yield 0x1100 + i // 588
            yield 0x1161 + (i % 588) // 28
            if i % 28:
                yield 0x11A7 + i % 28
        elif cp in decomp:
            for child in decomp[cp]:
                yield from expand(child)
        else:
            yield cp

    for cp in group_masks:
        valid.update(expand(cp))
    for name, values in (
        ("validRanges", valid), ("ignoredRanges", spec["ignored"]),
        ("markRanges", spec["cm"]), ("nonspacingRanges", spec["nsm"]),
        ("fencedRanges", [x[0] for x in spec["fenced"]]),
    ):
        array("Range", name, (f"{{{a}, {b}}}" for a,b in ranges(set(values))))

    whole = {}
    for w in spec["wholes"]:
        members = sorted(w["valid"] + w["confused"])
        extents = []
        for cp in members:
            bits = group_masks.get(cp, 0)
            for extent in extents:
                if extent[0] & bits:
                    extent[0] |= bits
                    extent[1].append(cp)
                    break
            else:
                extents.append([bits, [cp]])
        union = 0
        for bits, _ in extents:
            union |= bits
        for bits, points in extents:
            for cp in points:
                if cp in w["confused"]:
                    if cp in whole:
                        raise ValueError("Duplicate confusable member")
                    whole[cp] = union & ~bits
    array("Whole", "wholeMasks", (f"{{{cp}, {mask(bits)}}}" for cp,bits in sorted(whole.items())))

    sequence("mappings", spec["mapped"])
    sequence("decompositions", nf["decomp"])
    ranks = sorted((cp, i+1) for i, row in enumerate(nf["ranks"]) for cp in row)
    array("Rank", "ranks", (f"{{{cp}, {rank}}}" for cp,rank in ranks))
    excluded = set(nf["exclusions"])
    pairs = sorted((seq[0],seq[1],cp) for cp,seq in nf["decomp"]
                   if cp not in excluded and len(seq)==2)
    array("Composition", "compositions", (f"{{{a}, {b}, {cp}}}" for a,b,cp in pairs))

    nodes = [({}, False)]
    for emoji in spec["emoji"]:
        frontier = [0]
        for cp in emoji:
            children = []
            for index in frontier:
                edges = nodes[index][0]
                if cp not in edges:
                    edges[cp] = len(nodes)
                    nodes.append(({}, False))
                children.append(edges[cp])
            frontier = frontier + children if cp == 0xFE0F else children
        for index in frontier:
            nodes[index] = (nodes[index][0], True)
    edges, records = [], []
    for children, terminal in nodes:
        records.append(f"{{{len(edges)}, {len(children)}, {str(terminal).lower()}}}")
        edges.extend(f"{{{cp}, {index}}}" for cp,index in sorted(children.items()))
    array("EmojiNode", "emojiNodes", records)
    array("EmojiEdge", "emojiEdges", edges)
    lines.append(f"constexpr std::size_t maximumNonspacing{{{spec['nsm_max']}}};")
    return "\n".join(lines) + "\n"


def main():
    source, target = map(Path, sys.argv[1:])
    target.write_text(generate(load(source/"spec.json"), load(source/"nf.json")),
                      encoding="ascii", newline="\n")


if __name__ == "__main__":
    main()
