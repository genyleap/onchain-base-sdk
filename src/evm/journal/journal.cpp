module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

module onchain.evm.transaction.journal;

import :backend;
import onchain.core;
import onchain.crypto;
import onchain.evm.transaction.signing;

namespace onchain::evm::transaction::journal {

using signing::JournalError;
using signing::RecoveryRecord;

namespace backend {

namespace {

auto keyName(const core::UInt256& chain, const core::Address& sender, std::uint64_t nonce)
    -> std::string
{
    constexpr std::string_view digits{"0123456789abcdef"};
    std::string name{"v1-"};
    name.reserve(3 + 64 + 1 + 40 + 1 + 16);
    for (const auto byte : chain.bytes()) {
        name.push_back(digits[byte >> 4U]);
        name.push_back(digits[byte & 0xfU]);
    }
    name.push_back('-');
    for (const auto byte : sender.bytes()) {
        name.push_back(digits[byte >> 4U]);
        name.push_back(digits[byte & 0xfU]);
    }
    name.push_back('-');
    for (unsigned shift = 64; shift != 0;) {
        shift -= 4;
        name.push_back(digits[(nonce >> shift) & 0xfU]);
    }
    return name;
}

}

auto reserveRecord(
    DirectoryView directory,
    const crypto::KeccakProvider& provider,
    const RecoveryRecord& record) -> std::expected<void, JournalError>
{
    const auto identity = record.identity();
    const auto name = keyName(identity.chainId, identity.sender, identity.nonce);
    const auto encoded = record.encode(provider);
    if (!encoded) {
        return std::unexpected{JournalError::InvalidRecord};
    }
    if (!privateDirectory(directory)) {
        return std::unexpected{JournalError::Unavailable};
    }
    auto file = openNew(directory, name);
    if (!file) {
        return std::unexpected{file.error()};
    }
    // After exclusive creation, every uncertain result is terminal. Never unlink,
    // truncate or overwrite even an incomplete record.
    if (!privateRecord(**file) || !writeRecord(**file, *encoded) ||
        !commitRecord(directory, **file)) {
        return std::unexpected{JournalError::UnknownCommit};
    }
    return {};
}

auto loadRecord(
    DirectoryView directory,
    const crypto::KeccakProvider& provider,
    const core::UInt256& chain,
    const core::Address& sender,
    std::uint64_t nonce) -> std::expected<std::optional<RecoveryRecord>, JournalError>
{
    if (!privateDirectory(directory)) {
        return std::unexpected{JournalError::Unavailable};
    }
    auto file = openExisting(directory, keyName(chain, sender, nonce));
    if (!file) {
        return std::unexpected{file.error()};
    }
    if (!*file) {
        return std::nullopt;
    }
    if (!privateRecord(***file)) {
        return std::unexpected{JournalError::InvalidRecord};
    }
    std::array<std::uint8_t, RecoveryRecord::encodedSize + 1> bytes{};
    const auto size = readRecord(***file, bytes);
    if (!size) {
        return std::unexpected{size.error()};
    }
    if (*size != RecoveryRecord::encodedSize) {
        return std::unexpected{JournalError::InvalidRecord};
    }
    const auto record = RecoveryRecord::decode({bytes.data(), *size}, provider);
    if (!record) {
        return std::unexpected{JournalError::InvalidRecord};
    }
    const auto identity = record->identity();
    if (identity.chainId != chain || identity.sender != sender || identity.nonce != nonce) {
        return std::unexpected{JournalError::InvalidRecord};
    }
    return *record;
}

}

struct FileJournal::State final {
    backend::DirectoryOwner directory;
    const crypto::KeccakProvider& provider;
};

FileJournal::FileJournal(std::unique_ptr<State> state) noexcept : m_state{std::move(state)}
{
}

FileJournal::~FileJournal() = default;

auto FileJournal::open(std::string_view directory, const crypto::KeccakProvider& provider)
    -> std::expected<std::unique_ptr<FileJournal>, JournalError>
{
    auto opened = backend::openDirectory(directory);
    if (!opened) {
        return std::unexpected{opened.error()};
    }
    auto state = std::unique_ptr<State>{new State{std::move(*opened), provider}};
    return std::unique_ptr<FileJournal>{new FileJournal{std::move(state)}};
}

auto FileJournal::reserve(const RecoveryRecord& record) -> std::expected<void, JournalError>
{
    return backend::reserveRecord({m_state->directory.get()}, m_state->provider, record);
}

auto FileJournal::load(const core::UInt256& chain, const core::Address& sender, std::uint64_t nonce)
    const -> std::expected<std::optional<RecoveryRecord>, JournalError>
{
    return backend::loadRecord({m_state->directory.get()}, m_state->provider, chain, sender, nonce);
}

}
