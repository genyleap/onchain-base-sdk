#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <expected>
#include <filesystem>
#include <fstream>
#include <optional>
#include <span>
#include <string>
#include <system_error>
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
#include <sddl.h>
#else
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

import onchain.core;
import onchain.crypto;
import onchain.evm.transaction.signing;
import onchain.evm.transaction.journal;

namespace {

namespace fs = std::filesystem;
namespace crypto = onchain::crypto;
namespace signing = onchain::evm::transaction::signing;
using onchain::core::Address;
using onchain::core::Hash256;
using onchain::core::UInt256;
using onchain::evm::transaction::journal::FileJournal;
using signing::JournalError;
using signing::RecoveryRecord;

class Checksum final : public crypto::KeccakProvider {
public:
    [[nodiscard]] auto digest(std::span<const std::byte> bytes) const
        -> std::expected<Hash256, crypto::Error> override
    {
        if (fail) {
            return std::unexpected{crypto::Error::ProviderFailure};
        }
        Hash256::Bytes hash{};
        for (std::size_t i{}; i < bytes.size(); ++i) {
            hash[i % hash.size()] ^= std::to_integer<std::uint8_t>(bytes[i]);
        }
        return Hash256{hash};
    }

    bool fail{};
};

struct TempDirectory final {
    fs::path path;

    ~TempDirectory()
    {
        std::error_code error;
        fs::remove_all(path, error);
    }
};

auto record(
    const UInt256& chain,
    const Address& sender,
    std::uint8_t nonce,
    std::uint8_t hashByte,
    const Checksum& checksum) -> std::optional<RecoveryRecord>
{
    RecoveryRecord::Bytes bytes{};
    constexpr std::array<std::uint8_t, 5> header{0x4f, 0x42, 0x54, 0x58, 1};
    std::ranges::copy(header, bytes.begin());
    std::ranges::copy(chain.bytes(), bytes.begin() + 5);
    std::ranges::copy(sender.bytes(), bytes.begin() + 37);
    bytes[64] = nonce;
    bytes[96] = hashByte;
    const auto digest = checksum.digest(std::as_bytes(std::span{bytes}.first<97>()));
    if (!digest) {
        return std::nullopt;
    }
    std::ranges::copy(digest->bytes(), bytes.begin() + 97);
    const auto decoded = RecoveryRecord::decode(bytes, checksum);
    return decoded ? std::optional{*decoded} : std::nullopt;
}

// Fixed v1 interoperability fixture. The expected bytes and filename are
// independent of the production serializer and native backend.
int verifyPortableFormat(
    FileJournal& journal,
    const fs::path& directory,
    const UInt256& chain,
    const Address& sender,
    const Checksum& checksum)
{
    const auto original = record(chain, sender, 11, 0x77, checksum);
    const auto otherChain = UInt256::fromQuantity("0x14a35");
    const auto otherSender = Address::fromHex("0x2222222222222222222222222222222222222222");
    if (!original || !otherChain || !otherSender) {
        return 30;
    }
    const auto chainRecord = record(*otherChain, sender, 11, 0x78, checksum);
    const auto senderRecord = record(chain, *otherSender, 11, 0x79, checksum);
    if (!chainRecord || !senderRecord || !journal.reserve(*original) ||
        !journal.reserve(*chainRecord) || !journal.reserve(*senderRecord)) {
        return 31;
    }

    constexpr std::string_view prefix{
        "v1-0000000000000000000000000000000000000000000000000000000000014a34-"};
    constexpr std::string_view senderName{"1111111111111111111111111111111111111111"};
    constexpr std::string_view nonceName{"-000000000000000b"};
    const auto path =
        directory / (std::string{prefix} + std::string{senderName} + std::string{nonceName});
    std::array<std::uint8_t, 129> expected{};
    expected[0] = 0x4f;
    expected[1] = 0x42;
    expected[2] = 0x54;
    expected[3] = 0x58;
    expected[4] = 1;
    expected[34] = 1;
    expected[35] = 0x4a;
    expected[36] = 0x34;
    std::fill_n(expected.begin() + 37, 20, std::uint8_t{0x11});
    expected[64] = 11;
    expected[96] = 0x77;
    constexpr std::array<std::uint8_t, 32> digest{0x33, 0x42, 0x55, 0x12, 0x35, 0x11, 0x11, 0x11,
                                                  0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11,
                                                  0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11,
                                                  0x11, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    std::ranges::copy(digest, expected.begin() + 97);
    {
        std::ifstream input{path, std::ios::binary};
        std::array<std::uint8_t, 129> actual{};
        input.read(
            reinterpret_cast<char*>(actual.data()), static_cast<std::streamsize>(actual.size()));
        if (!input || actual != expected || input.peek() != std::char_traits<char>::eof()) {
            return 32;
        }
    }
    const auto chainLoaded = journal.load(*otherChain, sender, 11);
    const auto senderLoaded = journal.load(chain, *otherSender, 11);
    if (!chainLoaded || !*chainLoaded || (**chainLoaded).identity() != chainRecord->identity() ||
        !senderLoaded || !*senderLoaded ||
        (**senderLoaded).identity() != senderRecord->identity()) {
        return 33;
    }

    // A valid record stored under another identity is not a valid reservation.
    // These writes are deliberately confined to disposable test fixtures.
    const auto wrongPath =
        directory /
        (std::string{prefix} + "2222222222222222222222222222222222222222" + std::string{nonceName});
    {
        std::ofstream output{wrongPath, std::ios::binary | std::ios::trunc};
        output.write(
            reinterpret_cast<const char*>(expected.data()),
            static_cast<std::streamsize>(expected.size()));
        output.close();
        if (!output) {
            return 34;
        }
    }
    const auto wrong = journal.load(chain, *otherSender, 11);
    const auto blocked = journal.reserve(*senderRecord);
    if (wrong || wrong.error() != JournalError::InvalidRecord || blocked ||
        blocked.error() != JournalError::AlreadyReserved) {
        return 35;
    }
    {
        std::ofstream output{path, std::ios::binary | std::ios::app};
        output.put('\0');
        output.close();
        if (!output) {
            return 36;
        }
    }
    const auto trailing = journal.load(chain, sender, 11);
    if (trailing || trailing.error() != JournalError::InvalidRecord) {
        return 37;
    }

    using onchain::evm::transaction::journal::UserOperationKey;
    using onchain::evm::transaction::journal::UserOperationRecord;
    const auto entry = Address::fromHex("0x3333333333333333333333333333333333333333").value();
    const auto sponsor = Address::fromHex("0x4444444444444444444444444444444444444444").value();
    const auto nonce = UInt256::fromQuantity("0x10000000000000007").value();
    const auto digestValue = Hash256::fromHex(
        "0x5555555555555555555555555555555555555555555555555555555555555555").value();
    const UserOperationKey key{chain, entry, sender, nonce};
    const UserOperationRecord operation{key, digestValue, sponsor};
    const auto unobserved = journal.load(key);
    if (!unobserved || *unobserved || !journal.reserve(operation)) {
        return 38;
    }
    auto different = operation;
    different.userOpHash = Hash256{Hash256::Bytes{1}};
    const auto duplicate = journal.reserve(different);
    if (duplicate || duplicate.error() != JournalError::AlreadyReserved) {
        return 39;
    }
    auto lowNonce = operation;
    lowNonce.key.nonce = UInt256::fromQuantity("0x7").value();
    lowNonce.paymaster.reset();
    if (!journal.reserve(lowNonce)) {
        return 40;
    }
    auto otherEntry = operation;
    otherEntry.key.entryPoint = *otherSender;
    if (!journal.reserve(otherEntry)) {
        return 41;
    }
    auto invalid = operation;
    invalid.key.chainId = UInt256{};
    const auto invalidWrite = journal.reserve(invalid);
    if (invalidWrite || invalidWrite.error() != JournalError::InvalidRecord) {
        return 42;
    }
    const auto utf8 = directory.u8string();
    const auto reopened = FileJournal::open(
        {reinterpret_cast<const char*>(utf8.data()), utf8.size()}, checksum);
    if (!reopened) {
        return 43;
    }
    for (const auto& expectedOperation : {operation, lowNonce, otherEntry}) {
        const auto recovered = (*reopened)->load(expectedOperation.key);
        if (!recovered || !*recovered || **recovered != expectedOperation) {
            return 44;
        }
    }
    using onchain::evm::transaction::journal::SignedUserOperationRecord;
    const auto signedNonce = nonce.checkedAdd(UInt256::fromQuantity("0x1").value()).value();
    const UserOperationKey signedKey{chain, entry, sender, signedNonce};
    const UserOperationRecord signedIdentity{signedKey, digestValue, sponsor};
    const auto signedJson = R"({"sender":")" + sender.toHex() +
        R"(","nonce":")" + signedNonce.toQuantity() +
        R"(","paymaster":")" + sponsor.toHex() +
        R"(","signature":"0x010203"})";
    const SignedUserOperationRecord signedOperation{signedIdentity, signedJson};
    const auto signedMissing = journal.loadSigned(signedKey);
    const auto identityOnlySnapshot = journal.loadSigned(key);
    if (!signedMissing || *signedMissing || !identityOnlySnapshot ||
        *identityOnlySnapshot || !journal.reserve(signedOperation)) {
        return 48;
    }
    const auto signedRecovered = (*reopened)->loadSigned(signedKey);
    const auto signedIdentityRecovered = (*reopened)->load(signedKey);
    if (!signedRecovered || !*signedRecovered || **signedRecovered != signedOperation ||
        !signedIdentityRecovered || !*signedIdentityRecovered ||
        **signedIdentityRecovered != signedIdentity) {
        return 49;
    }
    auto invalidSnapshot = signedOperation;
    invalidSnapshot.signedOperationJson.clear();
    const auto invalidSigned = journal.reserve(invalidSnapshot);
    if (invalidSigned || invalidSigned.error() != JournalError::InvalidRecord) {
        return 50;
    }
    auto alteredSigned = signedOperation;
    const auto signatureOffset = alteredSigned.signedOperationJson.find("010203");
    if (signatureOffset == std::string::npos) {
        return 51;
    }
    alteredSigned.signedOperationJson[signatureOffset + 1] = '4';
    const auto duplicateSigned = journal.reserve(alteredSigned);
    const auto duplicateIdentity = journal.reserve(signedIdentity);
    if (duplicateSigned || duplicateSigned.error() != JournalError::AlreadyReserved ||
        duplicateIdentity || duplicateIdentity.error() != JournalError::AlreadyReserved) {
        return 51;
    }
    const auto signedPath = directory /
        ("uo1-0000000000000000000000000000000000000000000000000000000000014a34-"
         "3333333333333333333333333333333333333333-"
         "1111111111111111111111111111111111111111-"
         "0000000000000000000000000000000000000000000000010000000000000008");
    {
        std::fstream output{signedPath, std::ios::binary | std::ios::in | std::ios::out};
        output.seekp(-1, std::ios::end);
        output.put(static_cast<char>(0x00));
        output.close();
        if (!output) {
            return 52;
        }
    }
    const auto corruptedSigned = (*reopened)->loadSigned(signedKey);
    const auto reservedSigned = journal.reserve(signedOperation);
    if (corruptedSigned || corruptedSigned.error() != JournalError::InvalidRecord ||
        reservedSigned || reservedSigned.error() != JournalError::AlreadyReserved) {
        return 53;
    }
    // Independent fixed-width path, including the high nonce word.
    const auto operationPath = directory /
        ("uo1-0000000000000000000000000000000000000000000000000000000000014a34-"
         "3333333333333333333333333333333333333333-"
         "1111111111111111111111111111111111111111-"
         "0000000000000000000000000000000000000000000000010000000000000007");
    {
        std::ifstream input{operationPath, std::ios::binary};
        std::array<std::uint8_t, 193> stored{};
        input.read(reinterpret_cast<char*>(stored.data()), static_cast<std::streamsize>(stored.size()));
        if (!input || input.peek() != std::char_traits<char>::eof() ||
            stored[0] != 0x4f || stored[2] != 0x55 || stored[4] != 1 ||
            stored[100] != 1 || stored[108] != 7 || stored[109] != 0x55 ||
            stored[141] != 0x44) {
            return 45;
        }
    }
    {
        std::fstream output{operationPath, std::ios::binary | std::ios::in | std::ios::out};
        output.seekp(109);
        output.put(static_cast<char>(0x56));
        output.close();
        if (!output) {
            return 46;
        }
    }
    const auto corrupted = (*reopened)->load(key);
    const auto stillReserved = (*reopened)->reserve(operation);
    if (corrupted || corrupted.error() != JournalError::InvalidRecord ||
        stillReserved || stillReserved.error() != JournalError::AlreadyReserved) {
        return 47;
    }
    return 0;
}

#if defined(_WIN32)

auto utf8Path(const fs::path& path) -> std::string
{
    const auto encoded = path.u8string();
    return {reinterpret_cast<const char*>(encoded.data()), encoded.size()};
}

// Independent fixture: construct a private protected DACL from the current SID.
bool createDirectory(const fs::path& path, bool shared = false)
{
    HANDLE token{};
    if (!::OpenProcessToken(::GetCurrentProcess(), TOKEN_QUERY, &token)) {
        return false;
    }

    struct TokenBuffer {
        TOKEN_USER user{};
        std::array<std::byte, SECURITY_MAX_SID_SIZE> sid{};
    } buffer;

    DWORD size{};
    const auto read =
        ::GetTokenInformation(token, TokenUser, &buffer, static_cast<DWORD>(sizeof(buffer)), &size);
    static_cast<void>(::CloseHandle(token));
    if (!read) {
        return false;
    }
    LPWSTR rawSid{};
    if (!::ConvertSidToStringSidW(buffer.user.User.Sid, &rawSid)) {
        return false;
    }
    const std::wstring sid{rawSid};
    static_cast<void>(::LocalFree(rawSid));
    const auto sddl = L"O:" + sid + L"D:P(A;;FA;;;" + sid + L")" + (shared ? L"(A;;FR;;;WD)" : L"");
    PSECURITY_DESCRIPTOR descriptor{};
    if (!::ConvertStringSecurityDescriptorToSecurityDescriptorW(
            sddl.c_str(), SDDL_REVISION_1, &descriptor, nullptr)) {
        return false;
    }
    SECURITY_ATTRIBUTES attributes{sizeof(SECURITY_ATTRIBUTES), descriptor, FALSE};
    const auto created = ::CreateDirectoryW(path.c_str(), &attributes);
    static_cast<void>(::LocalFree(descriptor));
    return created != 0;
}

class Child final {
public:
    Child() = default;
    Child(const Child&) = delete;
    auto operator=(const Child&) -> Child& = delete;

    ~Child()
    {
        if (m_info.hProcess) {
            if (::WaitForSingleObject(m_info.hProcess, 0) == WAIT_TIMEOUT) {
                static_cast<void>(::TerminateProcess(m_info.hProcess, 99));
                static_cast<void>(::WaitForSingleObject(m_info.hProcess, 5000));
            }
            static_cast<void>(::CloseHandle(m_info.hProcess));
        }
        if (m_info.hThread) {
            static_cast<void>(::CloseHandle(m_info.hThread));
        }
    }

    bool start(const fs::path& directory, std::wstring_view mode)
    {
        std::array<wchar_t, 32768> executable{};
        const auto length =
            ::GetModuleFileNameW(nullptr, executable.data(), static_cast<DWORD>(executable.size()));
        if (length == 0 || length >= executable.size()) {
            return false;
        }
        auto command = std::wstring{L"\""} + executable.data() + L"\" --child \"" +
                       directory.native() + L"\" " + std::wstring{mode};
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        return ::CreateProcessW(
                   executable.data(),
                   command.data(),
                   nullptr,
                   nullptr,
                   FALSE,
                   CREATE_SUSPENDED,
                   nullptr,
                   nullptr,
                   &startup,
                   &m_info) != 0;
    }

    bool resume() const noexcept
    {
        return ::ResumeThread(m_info.hThread) != static_cast<DWORD>(-1);
    }

    auto result() const noexcept -> int
    {
        DWORD code{};
        if (::WaitForSingleObject(m_info.hProcess, 15000) != WAIT_OBJECT_0 ||
            !::GetExitCodeProcess(m_info.hProcess, &code) || code > 99) {
            return -1;
        }
        return static_cast<int>(code);
    }

private:
    PROCESS_INFORMATION m_info{};
};

#else

auto childResult(pid_t child) -> int
{
    int status{};
    if (child <= 0 || ::waitpid(child, &status, 0) != child || !WIFEXITED(status)) {
        return -1;
    }
    return WEXITSTATUS(status);
}

#endif

}

#if !defined(_WIN32)
int main()
{
    std::array<char, 40> pattern{"/tmp/onchain-journal-XXXXXX"};
    const auto* root = ::mkdtemp(pattern.data());
    if (!root) {
        return 1;
    }
    const TempDirectory temporary{root};
    const auto directory = temporary.path / "private";
    if (::mkdir(directory.c_str(), 0700) != 0) {
        return 2;
    }
    const auto chain = UInt256::fromQuantity("0x14a34");
    const auto sender = Address::fromHex("0x1111111111111111111111111111111111111111");
    Checksum checksum;
    if (!chain || !sender) {
        return 3;
    }
    const auto first = record(*chain, *sender, 7, 1, checksum);
    const auto conflict = record(*chain, *sender, 7, 2, checksum);
    const auto second = record(*chain, *sender, 8, 3, checksum);
    const auto interrupted = record(*chain, *sender, 9, 4, checksum);
    if (!first || !conflict || !second || !interrupted) {
        return 4;
    }
    const auto symlink = temporary.path / "alias";
    if (::symlink(directory.c_str(), symlink.c_str()) != 0 ||
        FileJournal::open(symlink.string(), checksum) ||
        FileJournal::open((temporary.path / "missing").string(), checksum)) {
        return 5;
    }
    if (::chmod(directory.c_str(), 0755) != 0 || FileJournal::open(directory.string(), checksum) ||
        ::chmod(directory.c_str(), 0700) != 0) {
        return 6;
    }
    {
        const auto opened = FileJournal::open(directory.string(), checksum);
        if (!opened) {
            return 7;
        }
        const auto missing = (*opened)->load(*chain, *sender, 7);
        if (!missing || *missing) {
            return 8;
        }
        checksum.fail = true;
        const auto rejected = (*opened)->reserve(*first);
        checksum.fail = false;
        if (rejected || rejected.error() != JournalError::InvalidRecord ||
            !fs::is_empty(directory) || !(*opened)->reserve(*first)) {
            return 9;
        }
        const auto duplicate = (*opened)->reserve(*conflict);
        if (duplicate || duplicate.error() != JournalError::AlreadyReserved) {
            return 10;
        }
    }
    // New process, fresh open and exit without running destructors.
    const auto child = ::fork();
    if (child == 0) {
        const auto opened = FileJournal::open(directory.string(), checksum);
        if (!opened) {
            ::_exit(1);
        }
        const auto loaded = (*opened)->load(*chain, *sender, 7);
        if (!loaded || !*loaded || (**loaded).identity() != first->identity()) {
            ::_exit(2);
        }
        ::_exit((*opened)->reserve(*second) ? 0 : 3);
    }
    if (childResult(child) != 0) {
        return 11;
    }
    const auto opened = FileJournal::open(directory.string(), checksum);
    if (!opened) {
        return 12;
    }
    // The compatibility class must read the exact same on-disk format.
#if defined(__linux__)
    const auto legacy =
        onchain::evm::transaction::journal::LinuxJournal::open(directory.string(), checksum);
    if (!legacy) {
        return 21;
    }
    const auto legacyLoaded = (*legacy)->load(*chain, *sender, 8);
    if (!legacyLoaded || !*legacyLoaded || (**legacyLoaded).identity() != second->identity()) {
        return 22;
    }
#endif
    const auto loaded = (*opened)->load(*chain, *sender, 8);
    if (!loaded || !*loaded || (**loaded).identity() != second->identity()) {
        return 13;
    }
    // Two independent processes compete for one new nonce.
    const auto racing = record(*chain, *sender, 10, 5, checksum);
    const auto racingConflict = record(*chain, *sender, 10, 6, checksum);
    if (!racing || !racingConflict) {
        return 14;
    }
    int start[2]{};
    if (::pipe(start) != 0) {
        return 15;
    }
    const auto launch = [&](const RecoveryRecord& candidate) {
        const auto pid = ::fork();
        if (pid == 0) {
            static_cast<void>(::close(start[1]));
            char token{};
            if (::read(start[0], &token, 1) != 1) {
                ::_exit(3);
            }
            static_cast<void>(::close(start[0]));
            const auto journal = FileJournal::open(directory.string(), checksum);
            if (!journal) {
                ::_exit(4);
            }
            const auto result = (*journal)->reserve(candidate);
            ::_exit(result ? 0 : result.error() == JournalError::AlreadyReserved ? 1 : 2);
        }
        return pid;
    };
    const auto left = launch(*racing);
    const auto right = launch(*racingConflict);
    static_cast<void>(::close(start[0]));
    const auto released = ::write(start[1], "xx", 2);
    static_cast<void>(::close(start[1]));
    const auto leftResult = childResult(left);
    const auto rightResult = childResult(right);
    if (released != 2 ||
        !((leftResult == 0 && rightResult == 1) || (leftResult == 1 && rightResult == 0))) {
        return 16;
    }
    const auto winner = (*opened)->load(*chain, *sender, 10);
    if (!winner || !*winner ||
        (**winner).identity() !=
            (leftResult == 0 ? racing->identity() : racingConflict->identity())) {
        return 17;
    }
    // Simulate an interrupted write by shortening an existing reservation.
    // This is a controlled test fixture, not a storage repair operation.
    if (!(*opened)->reserve(*interrupted)) {
        return 18;
    }
    fs::path partial;
    for (const auto& entry : fs::directory_iterator(directory)) {
        if (entry.path().filename().string().ends_with("-0000000000000009")) {
            partial = entry.path();
        }
    }
    if (partial.empty()) {
        return 19;
    }
    fs::resize_file(partial, 17);
    const auto damaged = (*opened)->load(*chain, *sender, 9);
    const auto blocked = (*opened)->reserve(*interrupted);
    if (damaged || damaged.error() != JournalError::InvalidRecord || blocked ||
        blocked.error() != JournalError::AlreadyReserved) {
        return 20;
    }
    return verifyPortableFormat(**opened, directory, *chain, *sender, checksum);
}

#else

int wmain(int argc, wchar_t** argv)
{
    const auto chain = UInt256::fromQuantity("0x14a34");
    const auto sender = Address::fromHex("0x1111111111111111111111111111111111111111");
    Checksum checksum;
    if (!chain || !sender) {
        return 3;
    }
    const auto first = record(*chain, *sender, 7, 1, checksum);
    const auto conflict = record(*chain, *sender, 7, 2, checksum);
    const auto second = record(*chain, *sender, 8, 3, checksum);
    const auto interrupted = record(*chain, *sender, 9, 4, checksum);
    const auto racing = record(*chain, *sender, 10, 5, checksum);
    const auto racingConflict = record(*chain, *sender, 10, 6, checksum);
    if (!first || !conflict || !second || !interrupted || !racing || !racingConflict) {
        return 4;
    }

    if (argc == 4 && std::wstring_view{argv[1]} == L"--child") {
        const auto journal = FileJournal::open(utf8Path(fs::path{argv[2]}), checksum);
        if (!journal) {
            ::ExitProcess(4);
        }
        const std::wstring_view mode{argv[3]};
        if (mode == L"reopen") {
            const auto loaded = (*journal)->load(*chain, *sender, 7);
            if (!loaded || !*loaded || (**loaded).identity() != first->identity()) {
                ::ExitProcess(2);
            }
            ::ExitProcess((*journal)->reserve(*second) ? 0 : 3);
        }
        if (mode != L"left" && mode != L"right") {
            ::ExitProcess(5);
        }
        const auto result = (*journal)->reserve(mode == L"left" ? *racing : *racingConflict);
        ::ExitProcess(result ? 0 : result.error() == JournalError::AlreadyReserved ? 1 : 2);
    }
    if (argc != 1) {
        return 100;
    }

    fs::path root;
    for (unsigned attempt{}; attempt < 16; ++attempt) {
        auto candidate = fs::temp_directory_path() /
                         (L"onchain-journal-" + std::to_wstring(::GetCurrentProcessId()) + L"-" +
                          std::to_wstring(attempt));
        if (createDirectory(candidate)) {
            root = std::move(candidate);
            break;
        }
    }
    if (root.empty()) {
        return 1;
    }
    const TempDirectory temporary{std::move(root)};
    const auto directory = temporary.path / L"private";
    const auto shared = temporary.path / L"shared";
    if (!createDirectory(directory) || !createDirectory(shared, true)) {
        return 2;
    }
    if (FileJournal::open(utf8Path(shared), checksum) ||
        FileJournal::open(utf8Path(temporary.path / L"missing"), checksum)) {
        return 5;
    }
    {
        const auto opened = FileJournal::open(utf8Path(directory), checksum);
        if (!opened) {
            return 7;
        }
        const auto missing = (*opened)->load(*chain, *sender, 7);
        if (!missing || *missing) {
            return 8;
        }
        checksum.fail = true;
        const auto rejected = (*opened)->reserve(*first);
        checksum.fail = false;
        if (rejected || rejected.error() != JournalError::InvalidRecord ||
            !fs::is_empty(directory) || !(*opened)->reserve(*first)) {
            return 9;
        }
        const auto duplicate = (*opened)->reserve(*conflict);
        if (duplicate || duplicate.error() != JournalError::AlreadyReserved) {
            return 10;
        }
    }

    Child reopened;
    if (!reopened.start(directory, L"reopen") || !reopened.resume() || reopened.result() != 0) {
        return 11;
    }
    const auto opened = FileJournal::open(utf8Path(directory), checksum);
    if (!opened) {
        return 12;
    }
    const auto loaded = (*opened)->load(*chain, *sender, 8);
    if (!loaded || !*loaded || (**loaded).identity() != second->identity()) {
        return 13;
    }

    Child left;
    Child right;
    if (!left.start(directory, L"left") || !right.start(directory, L"right") || !left.resume() ||
        !right.resume()) {
        return 15;
    }
    const auto leftResult = left.result();
    const auto rightResult = right.result();
    if (!((leftResult == 0 && rightResult == 1) || (leftResult == 1 && rightResult == 0))) {
        return 16;
    }
    const auto winner = (*opened)->load(*chain, *sender, 10);
    if (!winner || !*winner ||
        (**winner).identity() !=
            (leftResult == 0 ? racing->identity() : racingConflict->identity())) {
        return 17;
    }

    if (!(*opened)->reserve(*interrupted)) {
        return 18;
    }
    fs::path partial;
    for (const auto& entry : fs::directory_iterator(directory)) {
        if (entry.path().filename().wstring().ends_with(L"-0000000000000009")) {
            partial = entry.path();
        }
    }
    if (partial.empty()) {
        return 19;
    }
    const auto link = directory / L"hardlink-fixture";
    if (!::CreateHardLinkW(link.c_str(), partial.c_str(), nullptr)) {
        return 20;
    }
    const auto linked = (*opened)->load(*chain, *sender, 9);
    if (linked || linked.error() != JournalError::InvalidRecord || !fs::remove(link)) {
        return 21;
    }
    fs::resize_file(partial, 17);
    const auto damaged = (*opened)->load(*chain, *sender, 9);
    const auto blocked = (*opened)->reserve(*interrupted);
    if (damaged || damaged.error() != JournalError::InvalidRecord || blocked ||
        blocked.error() != JournalError::AlreadyReserved) {
        return 22;
    }
    return verifyPortableFormat(**opened, directory, *chain, *sender, checksum);
}

#endif
