module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <aclapi.h>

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

    auto operator=(Handle&& other) noexcept -> Handle&
    {
        if (this != &other) {
            if (valid()) {
                static_cast<void>(::CloseHandle(m_value));
            }
            m_value = other.release();
        }
        return *this;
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
               ::SetSecurityDescriptorControl(&m_descriptor, SE_DACL_PROTECTED, SE_DACL_PROTECTED);
    }

    [[nodiscard]] auto attributes() noexcept -> SECURITY_ATTRIBUTES*
    {
        return &m_attributes;
    }

private:
    TokenBuffer m_token{};
    alignas(DWORD) std::
        array<std::byte, sizeof(ACL) + sizeof(ACCESS_ALLOWED_ACE) + SECURITY_MAX_SID_SIZE> m_acl{};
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
        file,
        SE_FILE_OBJECT,
        OWNER_SECURITY_INFORMATION | DACL_SECURITY_INFORMATION,
        &owner,
        nullptr,
        &acl,
        nullptr,
        &raw);
    const std::unique_ptr<void, decltype([](void* value) {
                              static_cast<void>(::LocalFree(value));
                          })>
        descriptor{raw};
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
            !::IsValidSid(sid) || !::EqualSid(sid, token.user.User.Sid)) {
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
    return ::GetFileType(handle) == FILE_TYPE_DISK && ::GetFileInformationByHandle(handle, &info) &&
           (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) == 0 &&
           ((info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) == directory &&
           (directory || info.nNumberOfLinks == 1) && privateAccess(handle);
}

}

struct Directory final {
    Handle handle;
    std::wstring path;
};

struct RecordFile final {
    Handle handle{INVALID_HANDLE_VALUE};
};

void DirectoryDeleter::operator()(Directory* directory) const noexcept
{
    delete directory;
}

void RecordDeleter::operator()(RecordFile* file) const noexcept
{
    delete file;
}

bool privateDirectory(DirectoryView directory) noexcept
{
    return directory.directory && plainDiskObject(directory.directory->handle.get(), true);
}

bool privateRecord(const RecordFile& file) noexcept
{
    return plainDiskObject(file.handle.get(), false);
}

auto openDirectory(std::string_view directory) -> std::expected<DirectoryOwner, JournalError>
{
    if (directory.empty() || directory.size() > 32767 ||
        directory.find('\0') != std::string_view::npos) {
        return std::unexpected{JournalError::Unavailable};
    }
    const auto length = static_cast<int>(directory.size());
    const auto count =
        ::MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, directory.data(), length, nullptr, 0);
    if (count <= 0) {
        return std::unexpected{JournalError::Unavailable};
    }
    std::wstring wide(static_cast<std::size_t>(count), L'\0');
    if (::MultiByteToWideChar(
            CP_UTF8, MB_ERR_INVALID_CHARS, directory.data(), length, wide.data(), count) != count) {
        return std::unexpected{JournalError::Unavailable};
    }
    Handle handle{::CreateFileW(
        wide.c_str(),
        FILE_READ_ATTRIBUTES | READ_CONTROL,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr,
        OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
        nullptr)};
    if (!handle.valid() || !plainDiskObject(handle.get(), true)) {
        return std::unexpected{JournalError::Unavailable};
    }
    std::array<wchar_t, 16> filesystem{};
    DWORD flags{};
    if (!::GetVolumeInformationByHandleW(
            handle.get(),
            nullptr,
            0,
            nullptr,
            nullptr,
            &flags,
            filesystem.data(),
            static_cast<DWORD>(filesystem.size())) ||
        std::wstring_view{filesystem.data()} != L"NTFS" || (flags & FILE_PERSISTENT_ACLS) == 0) {
        return std::unexpected{JournalError::Unavailable};
    }
    std::wstring path(32768, L'\0');
    const auto size = ::GetFinalPathNameByHandleW(
        handle.get(),
        path.data(),
        static_cast<DWORD>(path.size()),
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
    return DirectoryOwner{new Directory{std::move(handle), std::move(path)}};
}

static auto recordPath(DirectoryView directory, std::string_view name) -> std::wstring
{
    auto path = directory.directory->path;
    if (path.back() != L'\\') {
        path.push_back(L'\\');
    }
    for (const auto character : name) {
        path.push_back(static_cast<wchar_t>(character));
    }
    return path;
}

auto openNew(DirectoryView directory, std::string_view name)
    -> std::expected<RecordOwner, JournalError>
{
    PrivateSecurity security;
    if (!security.prepare()) {
        return std::unexpected{JournalError::Unavailable};
    }
    const auto path = recordPath(directory, name);
    RecordOwner storage{new RecordFile{}};
    Handle file{::CreateFileW(
        path.c_str(),
        GENERIC_WRITE | READ_CONTROL,
        FILE_SHARE_READ,
        security.attributes(),
        CREATE_NEW,
        FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_WRITE_THROUGH,
        nullptr)};
    if (!file.valid()) {
        const auto error = ::GetLastError();
        return std::unexpected{
            error == ERROR_FILE_EXISTS || error == ERROR_ALREADY_EXISTS
                ? JournalError::AlreadyReserved
                : JournalError::Unavailable};
    }
    storage->handle = std::move(file);
    return storage;
}

auto openExisting(DirectoryView directory, std::string_view name)
    -> std::expected<std::optional<RecordOwner>, JournalError>
{
    const auto path = recordPath(directory, name);
    RecordOwner storage{new RecordFile{}};
    Handle file{::CreateFileW(
        path.c_str(),
        GENERIC_READ | READ_CONTROL,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr,
        OPEN_EXISTING,
        FILE_FLAG_OPEN_REPARSE_POINT,
        nullptr)};
    if (!file.valid()) {
        if (::GetLastError() == ERROR_FILE_NOT_FOUND) {
            return std::nullopt;
        }
        return std::unexpected{JournalError::Unavailable};
    }
    storage->handle = std::move(file);
    return std::optional{std::move(storage)};
}

bool writeRecord(RecordFile& file, std::span<const std::uint8_t> bytes) noexcept
{
    while (!bytes.empty()) {
        DWORD written{};
        if (!::WriteFile(
                file.handle.get(),
                bytes.data(),
                static_cast<DWORD>(bytes.size()),
                &written,
                nullptr) ||
            written == 0 || written > bytes.size()) {
            return false;
        }
        bytes = bytes.subspan(written);
    }
    return true;
}

auto readRecord(RecordFile& file, std::span<std::uint8_t> bytes) noexcept
    -> std::expected<std::size_t, JournalError>
{
    std::size_t offset{};
    while (offset < bytes.size()) {
        DWORD count{};
        if (!::ReadFile(
                file.handle.get(),
                bytes.data() + offset,
                static_cast<DWORD>(bytes.size() - offset),
                &count,
                nullptr) ||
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

bool commitRecord(DirectoryView, RecordFile& file) noexcept
{
    // NTFS write-through plus explicit file data/metadata flush.
    // A failed flush or close never authorizes dispatch.
    return ::FlushFileBuffers(file.handle.get()) && ::CloseHandle(file.handle.release());
}

}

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

}
