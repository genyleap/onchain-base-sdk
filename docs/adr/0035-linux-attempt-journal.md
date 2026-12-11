# ADR-0035 — Optional Linux local-filesystem attempt journal

Status: Accepted for bounded development at a336978; hosted run 48837558351 passed. Not production approval.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.
Related: P03, ADR-0032–0034.

## Decision

Introduce opt-in LinuxJournal in onchain.evm.transaction.journal, separately exported and disabled by default. Linux-only build fails explicitly on unsupported platforms. Depends inward on signing, core and crypto; no database, network, external dependency or custody. Native descriptors and operations stay in journal_linux.cpp with RAII. Caller provides an existing durably created private directory and explicit trusted Keccak provider. Reject a final-component symlink, wrong owner or non-0700 directory. Caller must protect ancestors, directory identity, provider lifetime and storage against modification; this is not a sandbox or authentication mechanism.

The fixed versioned filename is v1-<64 lowercase chain hex>-<40 lowercase sender hex>-<16 lowercase nonce hex>, using only typed identity bytes. No caller-controlled filename. O_CREAT|O_EXCL reserves a key across processes sharing a trusted local filesystem; no replacement, release, truncate or cleanup of a reservation. Write the exact 129-byte record, handle partial writes and EINTR, verify private regular file metadata, fsync file, close, then fsync directory before reporting success. After creation, an uncertain result is UnknownCommit and leaves the entry intact. Any existing key blocks future reserve, even malformed or partial. If a crash occurs before a reservation becomes durable, no write RPC is authorized by the journal-gated composition.

Load opens relative to the retained directory descriptor, rejects symlink/nonregular/wrong-owner/wrong-mode/multiply-linked records, reads at most 130 bytes, validates the exact record with caller-selected Keccak, and checks identity against the requested key. A concurrently incomplete read can fail; never infer non-delivery or permission to retry from a missing or damaged record. No listing, deletion, or repair API. Directory entry permanence, honest fsync, local filesystem semantics, protected ancestors and absence of external deletion or mutation are deployment requirements. Unsupported network filesystems and power-loss/storage-device behavior are not qualified.

## Verification

Private temporary directory, deterministic checksum fixture, missing and corrupt records, provider failure, directory permission/symlink rejection, duplicate different hash, process reopen and _exit after successful reserve, simultaneous competing processes using a pipe barrier, controlled truncation fixture blocking new reservation. Separate installed package consumer and ordinary-consumer isolation, neutral and journal graph, ASan/UBSan and dedicated hosted journal job. No live transaction. Actual mid-system-call crash and power-loss fault injection remain unverified.
