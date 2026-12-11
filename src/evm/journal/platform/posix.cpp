module;

#include <array>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <span>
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

import :backend;
import onchain.core;
import onchain.crypto;
import onchain.evm.transaction.signing;

namespace onchain::evm::transaction::journal {

using signing::JournalError;
using signing::RecoveryRecord;

namespace backend {

namespace {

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

    auto operator=(Descriptor&& other) noexcept -> Descriptor&
    {
        if (this != &other) {
            if (m_value >= 0) {
                static_cast<void>(::close(m_value));
            }
            m_value = other.release();
        }
        return *this;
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

auto openDescriptor(std::string_view directory) -> std::expected<Descriptor, JournalError>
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

}

struct Directory final {
    Descriptor descriptor;
};

struct RecordFile final {
    Descriptor descriptor{-1};
};

void DirectoryDeleter::operator()(Directory* directory) const noexcept
{
    delete directory;
}

void RecordDeleter::operator()(RecordFile* file) const noexcept
{
    delete file;
}

auto openDirectory(std::string_view directory) -> std::expected<DirectoryOwner, JournalError>
{
    auto fd = openDescriptor(directory);
    if (!fd) {
        return std::unexpected{fd.error()};
    }
    return DirectoryOwner{new Directory{std::move(*fd)}};
}

namespace {

auto descriptor(DirectoryView directory) noexcept -> int
{
    return directory.directory ? directory.directory->descriptor.get() : directory.legacy;
}

}

bool privateDirectory(DirectoryView directory) noexcept
{
    return privateDirectory(descriptor(directory));
}

auto openNew(DirectoryView directory, std::string_view name)
    -> std::expected<RecordOwner, JournalError>
{
    const std::string path{name};
    RecordOwner storage{new RecordFile{}};
    Descriptor file{::openat(
        descriptor(directory),
        path.c_str(),
        O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC | O_NOFOLLOW,
        0600)};
    if (file.get() < 0) {
        return std::unexpected{
            errno == EEXIST ? JournalError::AlreadyReserved : JournalError::Unavailable};
    }
    storage->descriptor = std::move(file);
    return storage;
}

auto openExisting(DirectoryView directory, std::string_view name)
    -> std::expected<std::optional<RecordOwner>, JournalError>
{
    const std::string path{name};
    RecordOwner storage{new RecordFile{}};
    Descriptor file{::openat(
        descriptor(directory), path.c_str(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK)};
    if (file.get() < 0) {
        if (errno == ENOENT) {
            return std::nullopt;
        }
        return std::unexpected{JournalError::Unavailable};
    }
    storage->descriptor = std::move(file);
    return std::optional{std::move(storage)};
}

bool privateRecord(const RecordFile& file) noexcept
{
    return privateRecord(file.descriptor.get());
}

bool writeRecord(RecordFile& file, std::span<const std::uint8_t> bytes) noexcept
{
    while (!bytes.empty()) {
        const auto count = ::write(file.descriptor.get(), bytes.data(), bytes.size());
        if (count < 0 && errno == EINTR) {
            continue;
        }
        if (count <= 0 || static_cast<std::size_t>(count) > bytes.size()) {
            return false;
        }
        bytes = bytes.subspan(static_cast<std::size_t>(count));
    }
    return true;
}

auto readRecord(RecordFile& file, std::span<std::uint8_t> bytes) noexcept
    -> std::expected<std::size_t, JournalError>
{
    std::size_t offset{};
    while (offset < bytes.size()) {
        const auto count =
            ::read(file.descriptor.get(), bytes.data() + offset, bytes.size() - offset);
        if (count < 0 && errno == EINTR) {
            continue;
        }
        if (count < 0 || static_cast<std::size_t>(count) > bytes.size() - offset) {
            return std::unexpected{JournalError::Unavailable};
        }
        if (count == 0) {
            break;
        }
        offset += static_cast<std::size_t>(count);
    }
    return offset;
}

bool commitRecord(DirectoryView directory, RecordFile& file) noexcept
{
#if defined(__APPLE__)
    return sync(file.descriptor.get()) && sync(descriptor(directory)) &&
           ::fcntl(file.descriptor.get(), F_FULLFSYNC) == 0 &&
           ::close(file.descriptor.release()) == 0;
#else
    return sync(file.descriptor.get()) && ::close(file.descriptor.release()) == 0 &&
           sync(descriptor(directory));
#endif
}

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
    auto fd = backend::openDescriptor(directory);
    if (!fd) {
        return std::unexpected{fd.error()};
    }
    auto journal = std::unique_ptr<LinuxJournal>{new LinuxJournal{fd->get(), provider}};
    static_cast<void>(fd->release());
    return journal;
}

auto LinuxJournal::reserve(const RecoveryRecord& record) -> std::expected<void, JournalError>
{
    return backend::reserveRecord({nullptr, m_directory}, m_provider, record);
}

auto LinuxJournal::load(
    const core::UInt256& chain,
    const core::Address& sender,
    std::uint64_t nonce) const -> std::expected<std::optional<RecoveryRecord>, JournalError>
{
    return backend::loadRecord({nullptr, m_directory}, m_provider, chain, sender, nonce);
}

}
