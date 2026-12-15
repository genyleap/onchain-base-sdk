module;

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <span>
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

namespace {

constexpr core::Address zeroAddress{core::Address::Bytes{}};
constexpr core::Hash256 zeroHash{core::Hash256::Bytes{}};
constexpr std::array<std::uint8_t, 5> userOperationHeader{0x4f, 0x42, 0x55, 0x4f, 1};
constexpr std::size_t chainOffset = userOperationHeader.size();
constexpr std::size_t entryOffset = chainOffset + core::UInt256::Bytes{}.size();
constexpr std::size_t senderOffset = entryOffset + core::Address::Bytes{}.size();
constexpr std::size_t nonceOffset = senderOffset + core::Address::Bytes{}.size();
constexpr std::size_t hashOffset = nonceOffset + core::UInt256::Bytes{}.size();
constexpr std::size_t sponsorOffset = hashOffset + core::Hash256::Bytes{}.size();
constexpr std::size_t checksumOffset = sponsorOffset + core::Address::Bytes{}.size();
constexpr std::size_t recordSize = checksumOffset + core::Hash256::Bytes{}.size();

auto validKey(const UserOperationKey& key) noexcept -> bool
{
    return key.chainId != core::UInt256{} && key.entryPoint != zeroAddress &&
        key.sender != zeroAddress;
}

auto validRecord(const UserOperationRecord& record) noexcept -> bool
{
    return validKey(record.key) && record.userOpHash != zeroHash &&
        (!record.paymaster || *record.paymaster != zeroAddress);
}

auto userOperationName(const UserOperationKey& key) -> std::string
{
    // All fields have fixed-width canonical encoding; no path separators.
    return "uo1-" + core::Hash256{key.chainId.bytes()}.toHex().substr(2) + "-" +
        key.entryPoint.toHex().substr(2) + "-" + key.sender.toHex().substr(2) + "-" +
        core::Hash256{key.nonce.bytes()}.toHex().substr(2);
}

template<class Value>
auto readValue(std::span<const std::uint8_t, recordSize> bytes, std::size_t offset) noexcept
    -> Value
{
    typename Value::Bytes value{};
    std::ranges::copy(bytes.subspan(offset, value.size()), value.begin());
    return Value{value};
}

auto encodeUserOperation(const UserOperationRecord& record,
    const crypto::KeccakProvider& provider)
    -> std::expected<std::array<std::uint8_t, recordSize>, JournalError>
{
    if (!validRecord(record)) {
        return std::unexpected{JournalError::InvalidRecord};
    }
    std::array<std::uint8_t, recordSize> bytes{};
    std::ranges::copy(userOperationHeader, bytes.begin());
    std::ranges::copy(record.key.chainId.bytes(), bytes.begin() + chainOffset);
    std::ranges::copy(record.key.entryPoint.bytes(), bytes.begin() + entryOffset);
    std::ranges::copy(record.key.sender.bytes(), bytes.begin() + senderOffset);
    std::ranges::copy(record.key.nonce.bytes(), bytes.begin() + nonceOffset);
    std::ranges::copy(record.userOpHash.bytes(), bytes.begin() + hashOffset);
    std::ranges::copy(record.paymaster.value_or(zeroAddress).bytes(),
        bytes.begin() + sponsorOffset);
    const auto checksum = provider.digest(std::as_bytes(std::span{bytes}.first<checksumOffset>()));
    if (!checksum) {
        return std::unexpected{JournalError::InvalidRecord};
    }
    std::ranges::copy(checksum->bytes(), bytes.begin() + checksumOffset);
    return bytes;
}

auto decodeUserOperation(std::span<const std::uint8_t, recordSize> bytes,
    const UserOperationKey& key, const crypto::KeccakProvider& provider)
    -> std::expected<UserOperationRecord, JournalError>
{
    if (!std::ranges::equal(bytes.first<userOperationHeader.size()>(), userOperationHeader)) {
        return std::unexpected{JournalError::InvalidRecord};
    }
    const auto checksum = provider.digest(std::as_bytes(bytes.first<checksumOffset>()));
    if (!checksum || !std::ranges::equal(bytes.last<core::Hash256::Bytes{}.size()>(),
            checksum->bytes())) {
        return std::unexpected{JournalError::InvalidRecord};
    }
    const auto sponsor = readValue<core::Address>(bytes, sponsorOffset);
    const UserOperationRecord record{
        {readValue<core::UInt256>(bytes, chainOffset),
         readValue<core::Address>(bytes, entryOffset),
         readValue<core::Address>(bytes, senderOffset),
         readValue<core::UInt256>(bytes, nonceOffset)},
        readValue<core::Hash256>(bytes, hashOffset),
        sponsor == zeroAddress ? std::nullopt : std::optional{sponsor}};
    if (!validRecord(record) || record.key != key) {
        return std::unexpected{JournalError::InvalidRecord};
    }
    return record;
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

auto FileJournal::reserve(const UserOperationRecord& record) -> std::expected<void, JournalError>
{
    const auto encoded = encodeUserOperation(record, m_state->provider);
    if (!encoded) {
        return std::unexpected{encoded.error()};
    }
    const backend::DirectoryView directory{m_state->directory.get()};
    if (!backend::privateDirectory(directory)) {
        return std::unexpected{JournalError::Unavailable};
    }
    auto file = backend::openNew(directory, userOperationName(record.key));
    if (!file) {
        return std::unexpected{file.error()};
    }
    if (!backend::privateRecord(**file) || !backend::writeRecord(**file, *encoded) ||
        !backend::commitRecord(directory, **file)) {
        return std::unexpected{JournalError::UnknownCommit};
    }
    return {};
}

auto FileJournal::load(const UserOperationKey& key) const
    -> std::expected<std::optional<UserOperationRecord>, JournalError>
{
    if (!validKey(key)) {
        return std::unexpected{JournalError::InvalidRecord};
    }
    const backend::DirectoryView directory{m_state->directory.get()};
    if (!backend::privateDirectory(directory)) {
        return std::unexpected{JournalError::Unavailable};
    }
    auto file = backend::openExisting(directory, userOperationName(key));
    if (!file) {
        return std::unexpected{file.error()};
    }
    if (!*file) {
        return std::nullopt;
    }
    if (!backend::privateRecord(***file)) {
        return std::unexpected{JournalError::InvalidRecord};
    }
    std::array<std::uint8_t, recordSize + 1> bytes{};
    const auto size = backend::readRecord(***file, bytes);
    if (!size) {
        return std::unexpected{size.error()};
    }
    if (*size != recordSize) {
        return std::unexpected{JournalError::InvalidRecord};
    }
    const auto record = decodeUserOperation(std::span{bytes}.first<recordSize>(), key,
        m_state->provider);
    if (!record) {
        return std::unexpected{record.error()};
    }
    return std::optional{*record};
}

}
