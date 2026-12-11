module;

#include <array>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#if defined(__APPLE__)
#include <sys/acl.h>
#include <sys/mount.h>
#endif

module onchain.evm.transaction.journal;

import onchain.core;
import onchain.crypto;
import onchain.evm.transaction.signing;

namespace onchain::evm::transaction::journal {

namespace {

using signing::JournalError;
using signing::RecoveryRecord;

class Descriptor final {
public:
    explicit Descriptor(int value) noexcept : m_value{value}
    {
    }

    ~Descriptor()
    {
        if (m_value >= 0) {
            static_cast<void>(::close(m_value));
        }
    }

    Descriptor(Descriptor&& other) noexcept : m_value{other.release()}
    {
    }

    Descriptor(const Descriptor&) = delete;
    auto operator=(const Descriptor&) -> Descriptor& = delete;

    [[nodiscard]] auto get() const noexcept -> int
    {
        return m_value;
    }

    [[nodiscard]] auto release() noexcept -> int
    {
        const auto value = m_value;
        m_value = -1;
        return value;
    }

private:
    int m_value;
};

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

bool sync(int fd) noexcept
{
    int result;
    do {
        result = ::fsync(fd);
    } while (result < 0 && errno == EINTR);
    return result == 0;
}

bool privateAccess(int fd) noexcept
{
#if defined(__APPLE__)
    // Extended ACLs can grant access beyond the POSIX permission bits.
    // Reject all extended ACLs and non-local/non-APFS storage in this candidate.
    struct statfs volume {};
    if (::fstatfs(fd, &volume) != 0 || (volume.f_flags & MNT_LOCAL) == 0 ||
        std::string_view{volume.f_fstypename} != "apfs") {
        return false;
    }
    const auto acl = ::acl_get_fd_np(fd, ACL_TYPE_EXTENDED);
    if (acl) {
        static_cast<void>(::acl_free(acl));
        return false;
    }
    return errno == ENOENT;
#else
    static_cast<void>(fd);
    return true;
#endif
}

bool privateDirectory(int fd) noexcept
{
    struct stat info {};

    return ::fstat(fd, &info) == 0 && S_ISDIR(info.st_mode) && info.st_uid == ::geteuid() &&
           (info.st_mode & 07777) == 0700 && privateAccess(fd);
}

bool privateRecord(int fd) noexcept
{
    struct stat info {};

    return ::fstat(fd, &info) == 0 && S_ISREG(info.st_mode) && info.st_uid == ::geteuid() &&
           (info.st_mode & 07777) == 0600 && info.st_nlink == 1 && privateAccess(fd);
}

auto openDirectory(std::string_view directory) -> std::expected<Descriptor, JournalError>
{
    if (directory.empty() || directory.find('\0') != std::string_view::npos) {
        return std::unexpected{JournalError::Unavailable};
    }
    const std::string path{directory};
    Descriptor fd{::open(path.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW)};
    if (fd.get() < 0 || !privateDirectory(fd.get())) {
        return std::unexpected{JournalError::Unavailable};
    }
    return fd;
}

auto reserveRecord(
    int directory,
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
    Descriptor file{::openat(
        directory, name.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC | O_NOFOLLOW, 0600)};
    if (file.get() < 0) {
        return std::unexpected{
            errno == EEXIST ? JournalError::AlreadyReserved : JournalError::Unavailable};
    }
    // Once creation succeeds every uncertain failure is terminal. Never unlink,
    // truncate or overwrite, even when the record is incomplete.
    if (!privateRecord(file.get())) {
        return std::unexpected{JournalError::UnknownCommit};
    }
    std::size_t offset{};
    while (offset < encoded->size()) {
        const auto count = ::write(file.get(), encoded->data() + offset, encoded->size() - offset);
        if (count < 0 && errno == EINTR) {
            continue;
        }
        if (count <= 0) {
            return std::unexpected{JournalError::UnknownCommit};
        }
        offset += static_cast<std::size_t>(count);
    }
#if defined(__APPLE__)
    // APFS: synchronize directory metadata before requesting device flush.
    if (!sync(file.get()) || !sync(directory) || ::fcntl(file.get(), F_FULLFSYNC) != 0 ||
        ::close(file.release()) != 0) {
#else
    if (!sync(file.get()) || ::close(file.release()) != 0 || !sync(directory)) {
#endif
        return std::unexpected{JournalError::UnknownCommit};
    }
    return {};
}

auto loadRecord(
    int directory,
    const crypto::KeccakProvider& provider,
    const core::UInt256& chain,
    const core::Address& sender,
    std::uint64_t nonce) -> std::expected<std::optional<RecoveryRecord>, JournalError>
{
    if (!privateDirectory(directory)) {
        return std::unexpected{JournalError::Unavailable};
    }
    const auto name = keyName(chain, sender, nonce);
    Descriptor file{
        ::openat(directory, name.c_str(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK)};
    if (file.get() < 0) {
        if (errno == ENOENT) {
            return std::nullopt;
        }
        return std::unexpected{JournalError::Unavailable};
    }
    if (!privateRecord(file.get())) {
        return std::unexpected{JournalError::InvalidRecord};
    }
    std::array<std::uint8_t, RecoveryRecord::encodedSize + 1> bytes{};
    std::size_t offset{};
    while (offset < bytes.size()) {
        const auto count = ::read(file.get(), bytes.data() + offset, bytes.size() - offset);
        if (count < 0 && errno == EINTR) {
            continue;
        }
        if (count < 0) {
            return std::unexpected{JournalError::Unavailable};
        }
        if (count == 0) {
            break;
        }
        offset += static_cast<std::size_t>(count);
    }
    if (offset != RecoveryRecord::encodedSize) {
        return std::unexpected{JournalError::InvalidRecord};
    }
    const auto record = RecoveryRecord::decode({bytes.data(), offset}, provider);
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
    Descriptor directory;
    const crypto::KeccakProvider& provider;
};

FileJournal::FileJournal(std::unique_ptr<State> state) noexcept : m_state{std::move(state)}
{
}

FileJournal::~FileJournal() = default;

auto FileJournal::open(std::string_view directory, const crypto::KeccakProvider& provider)
    -> std::expected<std::unique_ptr<FileJournal>, JournalError>
{
    auto fd = openDirectory(directory);
    if (!fd) {
        return std::unexpected{fd.error()};
    }
    auto state = std::unique_ptr<State>{new State{std::move(*fd), provider}};
    return std::unique_ptr<FileJournal>{new FileJournal{std::move(state)}};
}

auto FileJournal::reserve(const RecoveryRecord& record) -> std::expected<void, JournalError>
{
    return reserveRecord(m_state->directory.get(), m_state->provider, record);
}

auto FileJournal::load(
    const core::UInt256& chain,
    const core::Address& sender,
    std::uint64_t nonce) const -> std::expected<std::optional<RecoveryRecord>, JournalError>
{
    return loadRecord(m_state->directory.get(), m_state->provider, chain, sender, nonce);
}

LinuxJournal::LinuxJournal(int directory, const crypto::KeccakProvider& provider) noexcept
    : m_directory{directory}, m_provider{provider}
{
}

LinuxJournal::~LinuxJournal()
{
    static_cast<void>(::close(m_directory));
}

auto LinuxJournal::open(std::string_view directory, const crypto::KeccakProvider& provider)
    -> std::expected<std::unique_ptr<LinuxJournal>, JournalError>
{
    auto fd = openDirectory(directory);
    if (!fd) {
        return std::unexpected{fd.error()};
    }
    auto journal = std::unique_ptr<LinuxJournal>{new LinuxJournal{fd->get(), provider}};
    static_cast<void>(fd->release());
    return journal;
}

auto LinuxJournal::reserve(const RecoveryRecord& record) -> std::expected<void, JournalError>
{
    return reserveRecord(m_directory, m_provider, record);
}

auto LinuxJournal::load(
    const core::UInt256& chain,
    const core::Address& sender,
    std::uint64_t nonce) const -> std::expected<std::optional<RecoveryRecord>, JournalError>
{
    return loadRecord(m_directory, m_provider, chain, sender, nonce);
}

}
