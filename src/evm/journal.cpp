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

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <aclapi.h>
#elif defined(__linux__) || defined(__APPLE__)
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <sys/acl.h>
#include <sys/mount.h>
#endif
#else
#error Unsupported native journal platform
#endif

module onchain.evm.transaction.journal;

import onchain.core;
import onchain.crypto;
import onchain.evm.transaction.signing;

namespace onchain::evm::transaction::journal {

namespace {

using signing::JournalError;
using signing::RecoveryRecord;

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

#if defined(_WIN32)
class Handle final {
public:
    explicit Handle(HANDLE value) noexcept : m_value{value}
    {
    }

    ~Handle()
    {
        if (valid()) {
            static_cast<void>(::CloseHandle(m_value));
        }
    }

    Handle(Handle&& other) noexcept : m_value{other.release()}
    {
    }

    Handle(const Handle&) = delete;
    auto operator=(const Handle&) -> Handle& = delete;

    [[nodiscard]] auto get() const noexcept -> HANDLE
    {
        return m_value;
    }

    [[nodiscard]] bool valid() const noexcept
    {
        return m_value != INVALID_HANDLE_VALUE && m_value != nullptr;
    }

    [[nodiscard]] auto release() noexcept -> HANDLE
    {
        return std::exchange(m_value, INVALID_HANDLE_VALUE);
    }

private:
    HANDLE m_value;
};

struct TokenBuffer final {
    TOKEN_USER user{};
    std::array<std::byte, SECURITY_MAX_SID_SIZE> sid{};
};

bool currentUser(TokenBuffer& buffer) noexcept
{
    HANDLE raw{};
    if (!::OpenProcessToken(::GetCurrentProcess(), TOKEN_QUERY, &raw)) {
        return false;
    }
    const Handle token{raw};
    DWORD required{};
    return ::GetTokenInformation(
               token.get(), TokenUser, &buffer, static_cast<DWORD>(sizeof(buffer)), &required) &&
           ::IsValidSid(buffer.user.User.Sid);
}

class PrivateSecurity final {
public:
    [[nodiscard]] bool prepare() noexcept
    {
        auto* acl = reinterpret_cast<PACL>(m_acl.data());
        return currentUser(m_token) &&
               ::InitializeSecurityDescriptor(&m_descriptor, SECURITY_DESCRIPTOR_REVISION) &&
               ::InitializeAcl(acl, static_cast<DWORD>(m_acl.size()), ACL_REVISION) &&
               ::AddAccessAllowedAce(acl, ACL_REVISION, FILE_ALL_ACCESS, m_token.user.User.Sid) &&
               ::SetSecurityDescriptorOwner(&m_descriptor, m_token.user.User.Sid, FALSE) &&
               ::SetSecurityDescriptorDacl(&m_descriptor, TRUE, acl, FALSE) &&
               ::SetSecurityDescriptorControl(
                   &m_descriptor, SE_DACL_PROTECTED, SE_DACL_PROTECTED);
    }

    [[nodiscard]] auto attributes() noexcept -> SECURITY_ATTRIBUTES*
    {
        return &m_attributes;
    }

private:
    TokenBuffer m_token{};
    alignas(DWORD) std::array<std::byte, sizeof(ACL) + sizeof(ACCESS_ALLOWED_ACE) +
                                          SECURITY_MAX_SID_SIZE> m_acl{};
    SECURITY_DESCRIPTOR m_descriptor{};
    SECURITY_ATTRIBUTES m_attributes{sizeof(SECURITY_ATTRIBUTES), &m_descriptor, FALSE};
};

bool privateAccess(HANDLE file) noexcept
{
    TokenBuffer token;
    if (!currentUser(token)) {
        return false;
    }
    PSID owner{};
    PACL acl{};
    PSECURITY_DESCRIPTOR raw{};
    const auto result = ::GetSecurityInfo(
        file, SE_FILE_OBJECT, OWNER_SECURITY_INFORMATION | DACL_SECURITY_INFORMATION,
        &owner, nullptr, &acl, nullptr, &raw);
    const std::unique_ptr<void, decltype([](void* value) {
                              static_cast<void>(::LocalFree(value));
                          })> descriptor{raw};
    if (result != ERROR_SUCCESS || !raw || !owner || !acl || !::IsValidSid(owner) ||
        !::EqualSid(owner, token.user.User.Sid) || !::IsValidAcl(acl)) {
        return false;
    }
    SECURITY_DESCRIPTOR_CONTROL control{};
    DWORD revision{};
    if (!::GetSecurityDescriptorControl(raw, &control, &revision) ||
        (control & SE_DACL_PROTECTED) == 0 || acl->AceCount == 0) {
        return false;
    }
    bool directAccess{};
    for (DWORD index{}; index < acl->AceCount; ++index) {
        void* entry{};
        if (!::GetAce(acl, index, &entry)) {
            return false;
        }
        const auto* header = static_cast<const ACE_HEADER*>(entry);
        if (header->AceType != ACCESS_ALLOWED_ACE_TYPE ||
            header->AceSize < offsetof(ACCESS_ALLOWED_ACE, SidStart) + 8) {
            return false;
        }
        auto* ace = static_cast<ACCESS_ALLOWED_ACE*>(entry);
        auto* sid = &ace->SidStart;
        if (::GetSidLengthRequired(static_cast<SID*>(static_cast<void*>(sid))->SubAuthorityCount) >
                header->AceSize - offsetof(ACCESS_ALLOWED_ACE, SidStart) ||
            !::IsValidSid(sid) ||
            !::EqualSid(sid, token.user.User.Sid)) {
            return false;
        }
        if ((header->AceFlags & INHERIT_ONLY_ACE) == 0) {
            directAccess = true;
        }
    }
    return directAccess;
}

bool plainDiskObject(HANDLE handle, bool directory) noexcept
{
    BY_HANDLE_FILE_INFORMATION info{};
    return ::GetFileType(handle) == FILE_TYPE_DISK &&
           ::GetFileInformationByHandle(handle, &info) &&
           (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) == 0 &&
           ((info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) == directory &&
           (directory || info.nNumberOfLinks == 1) && privateAccess(handle);
}

struct Directory final {
    Handle handle;
    std::wstring path;
};

using DirectoryView = const Directory&;
using NativeFile = Handle;

auto directoryView(const Directory& directory) noexcept -> DirectoryView
{
    return directory;
}

bool privateDirectory(DirectoryView directory) noexcept
{
    return plainDiskObject(directory.handle.get(), true);
}

bool privateRecord(const NativeFile& file) noexcept
{
    return plainDiskObject(file.get(), false);
}

auto openDirectory(std::string_view directory) -> std::expected<Directory, JournalError>
{
    if (directory.empty() || directory.size() > 32767 ||
        directory.find('\0') != std::string_view::npos) {
        return std::unexpected{JournalError::Unavailable};
    }
    const auto length = static_cast<int>(directory.size());
    const auto count = ::MultiByteToWideChar(
        CP_UTF8, MB_ERR_INVALID_CHARS, directory.data(), length, nullptr, 0);
    if (count <= 0) {
        return std::unexpected{JournalError::Unavailable};
    }
    std::wstring wide(static_cast<std::size_t>(count), L'\0');
    if (::MultiByteToWideChar(
            CP_UTF8, MB_ERR_INVALID_CHARS, directory.data(), length, wide.data(), count) != count) {
        return std::unexpected{JournalError::Unavailable};
    }
    Handle handle{::CreateFileW(
        wide.c_str(), FILE_READ_ATTRIBUTES | READ_CONTROL, FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
        nullptr)};
    if (!handle.valid() || !plainDiskObject(handle.get(), true)) {
        return std::unexpected{JournalError::Unavailable};
    }
    std::array<wchar_t, 16> filesystem{};
    DWORD flags{};
    if (!::GetVolumeInformationByHandleW(
            handle.get(), nullptr, 0, nullptr, nullptr, &flags, filesystem.data(),
            static_cast<DWORD>(filesystem.size())) ||
        std::wstring_view{filesystem.data()} != L"NTFS" ||
        (flags & FILE_PERSISTENT_ACLS) == 0) {
        return std::unexpected{JournalError::Unavailable};
    }
    std::wstring path(32768, L'\0');
    const auto size = ::GetFinalPathNameByHandleW(
        handle.get(), path.data(), static_cast<DWORD>(path.size()),
        FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
    if (size < 7 || size >= path.size()) {
        return std::unexpected{JournalError::Unavailable};
    }
    path.resize(size);
    // Local fixed drive only; no UNC, device namespace, or remote filesystem.
    if (!path.starts_with(L"\\\\?\\") || path[5] != L':' || path[6] != L'\\' ||
        ::GetDriveTypeW(path.substr(4, 3).c_str()) != DRIVE_FIXED) {
        return std::unexpected{JournalError::Unavailable};
    }
    return Directory{std::move(handle), std::move(path)};
}

auto recordPath(DirectoryView directory, std::string_view name) -> std::wstring
{
    auto path = directory.path;
    if (path.back() != L'\\') {
        path.push_back(L'\\');
    }
    for (const auto character : name) {
        path.push_back(static_cast<wchar_t>(character));
    }
    return path;
}

auto openNew(DirectoryView directory, std::string_view name)
    -> std::expected<NativeFile, JournalError>
{
    PrivateSecurity security;
    if (!security.prepare()) {
        return std::unexpected{JournalError::Unavailable};
    }
    const auto path = recordPath(directory, name);
    Handle file{::CreateFileW(
        path.c_str(), GENERIC_WRITE | READ_CONTROL, FILE_SHARE_READ, security.attributes(),
        CREATE_NEW, FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_WRITE_THROUGH, nullptr)};
    if (!file.valid()) {
        const auto error = ::GetLastError();
        return std::unexpected{error == ERROR_FILE_EXISTS || error == ERROR_ALREADY_EXISTS
                                   ? JournalError::AlreadyReserved
                                   : JournalError::Unavailable};
    }
    return file;
}

auto openExisting(DirectoryView directory, std::string_view name)
    -> std::expected<std::optional<NativeFile>, JournalError>
{
    const auto path = recordPath(directory, name);
    Handle file{::CreateFileW(
        path.c_str(), GENERIC_READ | READ_CONTROL, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
        OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr)};
    if (!file.valid()) {
        if (::GetLastError() == ERROR_FILE_NOT_FOUND) {
            return std::nullopt;
        }
        return std::unexpected{JournalError::Unavailable};
    }
    return std::optional{std::move(file)};
}

bool writeRecord(NativeFile& file, std::span<const std::uint8_t> bytes) noexcept
{
    while (!bytes.empty()) {
        DWORD written{};
        if (!::WriteFile(file.get(), bytes.data(), static_cast<DWORD>(bytes.size()), &written,
                         nullptr) ||
            written == 0 || written > bytes.size()) {
            return false;
        }
        bytes = bytes.subspan(written);
    }
    return true;
}

auto readRecord(NativeFile& file, std::span<std::uint8_t> bytes) noexcept
    -> std::expected<std::size_t, JournalError>
{
    std::size_t offset{};
    while (offset < bytes.size()) {
        DWORD count{};
        if (!::ReadFile(file.get(), bytes.data() + offset,
                        static_cast<DWORD>(bytes.size() - offset), &count, nullptr) ||
            count > bytes.size() - offset) {
            return std::unexpected{JournalError::Unavailable};
        }
        if (count == 0) {
            break;
        }
        offset += count;
    }
    return offset;
}

bool commitRecord(DirectoryView, NativeFile& file) noexcept
{
    // NTFS write-through plus explicit file data/metadata flush.
    // A failed flush or close never authorizes dispatch.
    return ::FlushFileBuffers(file.get()) && ::CloseHandle(file.release());
}

#else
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

using Directory = Descriptor;
using DirectoryView = int;
using NativeFile = Descriptor;

auto directoryView(const Directory& directory) noexcept -> DirectoryView
{
    return directory.get();
}

auto openNew(DirectoryView directory, std::string_view name)
    -> std::expected<NativeFile, JournalError>
{
    const std::string path{name};
    Descriptor file{::openat(
        directory, path.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC | O_NOFOLLOW, 0600)};
    if (file.get() < 0) {
        return std::unexpected{
            errno == EEXIST ? JournalError::AlreadyReserved : JournalError::Unavailable};
    }
    return file;
}

auto openExisting(DirectoryView directory, std::string_view name)
    -> std::expected<std::optional<NativeFile>, JournalError>
{
    const std::string path{name};
    Descriptor file{
        ::openat(directory, path.c_str(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK)};
    if (file.get() < 0) {
        if (errno == ENOENT) {
            return std::nullopt;
        }
        return std::unexpected{JournalError::Unavailable};
    }
    return std::optional{std::move(file)};
}

bool privateRecord(const NativeFile& file) noexcept
{
    return privateRecord(file.get());
}

bool writeRecord(NativeFile& file, std::span<const std::uint8_t> bytes) noexcept
{
    while (!bytes.empty()) {
        const auto count = ::write(file.get(), bytes.data(), bytes.size());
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

auto readRecord(NativeFile& file, std::span<std::uint8_t> bytes) noexcept
    -> std::expected<std::size_t, JournalError>
{
    std::size_t offset{};
    while (offset < bytes.size()) {
        const auto count = ::read(file.get(), bytes.data() + offset, bytes.size() - offset);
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

bool commitRecord(DirectoryView directory, NativeFile& file) noexcept
{
#if defined(__APPLE__)
    return sync(file.get()) && sync(directory) && ::fcntl(file.get(), F_FULLFSYNC) == 0 &&
           ::close(file.release()) == 0;
#else
    return sync(file.get()) && ::close(file.release()) == 0 && sync(directory);
#endif
}

#endif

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
    if (!privateRecord(*file) || !writeRecord(*file, *encoded) ||
        !commitRecord(directory, *file)) {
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
    if (!privateRecord(**file)) {
        return std::unexpected{JournalError::InvalidRecord};
    }
    std::array<std::uint8_t, RecoveryRecord::encodedSize + 1> bytes{};
    const auto size = readRecord(**file, bytes);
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
    Directory directory;
    const crypto::KeccakProvider& provider;
};

FileJournal::FileJournal(std::unique_ptr<State> state) noexcept : m_state{std::move(state)}
{
}

FileJournal::~FileJournal() = default;

auto FileJournal::open(std::string_view directory, const crypto::KeccakProvider& provider)
    -> std::expected<std::unique_ptr<FileJournal>, JournalError>
{
    auto opened = openDirectory(directory);
    if (!opened) {
        return std::unexpected{opened.error()};
    }
    auto state = std::unique_ptr<State>{new State{std::move(*opened), provider}};
    return std::unique_ptr<FileJournal>{new FileJournal{std::move(state)}};
}

auto FileJournal::reserve(const RecoveryRecord& record) -> std::expected<void, JournalError>
{
    return reserveRecord(directoryView(m_state->directory), m_state->provider, record);
}

auto FileJournal::load(
    const core::UInt256& chain,
    const core::Address& sender,
    std::uint64_t nonce) const -> std::expected<std::optional<RecoveryRecord>, JournalError>
{
    return loadRecord(directoryView(m_state->directory), m_state->provider, chain, sender, nonce);
}

#if defined(_WIN32)
// The original Linux-specific factory is deliberately unavailable on Windows.
LinuxJournal::LinuxJournal(int directory, const crypto::KeccakProvider& provider) noexcept
    : m_directory{directory}, m_provider{provider}
{
}

LinuxJournal::~LinuxJournal() = default;

auto LinuxJournal::open(std::string_view, const crypto::KeccakProvider&)
    -> std::expected<std::unique_ptr<LinuxJournal>, JournalError>
{
    return std::unexpected{JournalError::Unavailable};
}

auto LinuxJournal::reserve(const RecoveryRecord&) -> std::expected<void, JournalError>
{
    return std::unexpected{JournalError::Unavailable};
}

auto LinuxJournal::load(const core::UInt256&, const core::Address&, std::uint64_t) const
    -> std::expected<std::optional<RecoveryRecord>, JournalError>
{
    return std::unexpected{JournalError::Unavailable};
}

#else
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

#endif

}
