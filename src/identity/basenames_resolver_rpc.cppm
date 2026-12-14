module;

#include <cstdint>
#include <expected>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

export module onchain.identity.basenames.resolver.rpc;

import onchain.core;
import onchain.crypto;
import onchain.identity.basenames;
import onchain.evm.contract;
import onchain.identity.basenames.resolver;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

export namespace onchain::identity::basenames::resolver::rpc {

/** @brief Supported native read-only method; no arbitrary calldata. */
enum class Method {
    RegistryResolver,
    ForwardAddress,
    ReverseName
};

/** @brief Caller-selected block identity, rechecked at completion. */
struct Block final {
    core::UInt256 number;
    core::Hash256 hash;
};

/** @brief Registry resolver address or confirmed absence in the provider reply. */
struct RegistryRecord final {
    std::optional<core::Address> address;
};

/** @brief Forward address record or absence in the provider reply. */
struct AddressRecord final {
    std::optional<core::Address> address;
};

/** @brief Unverified reverse name candidate or absence in the provider reply. */
struct NameRecord final {
    std::optional<std::string> name;
};

/** @brief Distinct record types, including absence without conflating failure. */
using Record = std::variant<RegistryRecord, AddressRecord, NameRecord>;

/** @brief Owning block-correlated provider observation, not deployment or identity proof. */
struct Observation final {
    evm::contract::Call call;
    core::Hash256 node;
    Block block;
    Record record;
};

/** @brief Failure to correlate caller-supplied native record observations. */
enum class ConfirmationError {
    ZeroAccount,
    InvalidBlock,
    ObservationMismatch,
    MissingRegistryRecord,
    MissingName,
    MissingAddress,
    AddressMismatch
};

/** @brief Preserve validation, ABI and hash-provider failures. */
using ConfirmationFailure = std::variant<ConfirmationError, resolver::Failure, crypto::Error>;

/** @brief Caller-attested primary-name observation, not authenticated identity. */
struct PrimaryName final {
    core::Address account;
    evm::contract::Target registry;
    Block block;
    std::string name;
};

/**
 * @brief Correlate four trusted same-block native observations for an account.
 * @note Recompute reverse and forward nodes with the supplied Keccak provider;
 * compare full prepared calldata and exact targets for each record. The caller
 * authenticates the registry, provider and observation provenance. Only the
 * restricted ASCII name profile is accepted, not full ENSIP-15 normalization.
 * No RPC, independent deployment/finality proof, authorization or session issuance.
 * Inputs are borrowed during this call; output owns its name. Provider and
 * allocation exceptions may propagate; caller serializes provider access.
 */
[[nodiscard]] auto confirmPrimaryName(
    evm::contract::Target registry,
    const core::Address& account,
    Block block,
    const Observation& reverseRegistry,
    const Observation& reverseName,
    const Observation& forwardRegistry,
    const Observation& forwardAddress,
    const crypto::KeccakProvider& provider) -> std::expected<PrimaryName, ConfirmationFailure>;

/**
 * @brief Correlate the same native observations using the extended ASCII profile.
 * @note Explicit opt-in to nameHashExtendedAscii; the reverse name must already
 * be canonical lowercase. No implicit normalization, changed trust requirements,
 * full ENSIP-15, registration eligibility or authenticated identity claim.
 * Same borrowed inputs, owned output and provider contract as confirmPrimaryName.
 */
[[nodiscard]] auto confirmPrimaryNameExtendedAscii(
    evm::contract::Target registry,
    const core::Address& account,
    Block block,
    const Observation& reverseRegistry,
    const Observation& reverseName,
    const Observation& forwardRegistry,
    const Observation& forwardAddress,
    const crypto::KeccakProvider& provider) -> std::expected<PrimaryName, ConfirmationFailure>;

/**
 * @brief Correlate the same native observations using a caller-selected ENS normalizer.
 * @note Require the reverse record to already be byte-identical to its normalized
 * UTF-8 form. Preserve all exact chain, block, target, calldata and account checks.
 * Both providers and observation provenance are trusted by the caller. No implicit
 * normalization, default normalizer, RPC, registration or authentication.
 * Borrow inputs synchronously; output owns its name. Provider and allocation
 * exceptions may propagate; caller serializes provider access.
 */
[[nodiscard]] auto confirmPrimaryNameNormalizedUtf8(
    evm::contract::Target registry,
    const core::Address& account,
    Block block,
    const Observation& reverseRegistry,
    const Observation& reverseName,
    const Observation& forwardRegistry,
    const Observation& forwardAddress,
    const basenames::NameNormalizer& normalizer,
    const crypto::KeccakProvider& provider) -> std::expected<PrimaryName, ConfirmationFailure>;

/** @brief Local read-session validation and lifecycle failures. */
enum class Error {
    InvalidState,
    InvalidMethod,
    InvalidBlock,
    InvalidChainReply,
    ChainMismatch,
    InvalidCallReply,
    InvalidHeader,
    NoncanonicalBlock
};

/** @brief Preserve local, resolver, protocol, remote and transport failures. */
using ReadFailure = std::variant<
    Error,
    resolver::Failure,
    onchain::rpc::client::Failure,
    onchain::rpc::codec::RemoteError,
    onchain::rpc::codec::Error>;

/** @brief One-shot, caller-driven read session lifecycle. */
enum class Phase {
    Ready,
    ChainPending,
    CallPending,
    HeaderPending,
    Complete,
    Failed
};

/**
 * @brief Observe one native record with chain check, EIP-1898 call and height recheck.
 * @note Caller authenticates deployment and provider; no primary-name confirmation.
 * Borrow Client exclusively; serialize callbacks and advances on one execution context,
 * keep transport alive and drain accepted I/O even after destruction. No background
 * worker, retry, fallback, signing or submission. Allocation exceptions may propagate.
 */
class ReadSession final {
public:
    /** @brief Validate and own the exact prepared call before any dispatch. */
    [[nodiscard]] static auto create(
        onchain::rpc::client::Client& client,
        evm::contract::Target target,
        const core::Hash256& node,
        Method method,
        Block block,
        transport::Options options) -> std::expected<std::unique_ptr<ReadSession>, ReadFailure>;

    ReadSession(const ReadSession&) = delete;
    auto operator=(const ReadSession&) -> ReadSession& = delete;

    /** @brief Dispatch or consume one step; empty optional means pending, not absent record. */
    [[nodiscard]] auto advance() -> std::expected<std::optional<Observation>, ReadFailure>;

    /** @brief Return the current local lifecycle phase. */
    [[nodiscard]] Phase phase() const noexcept;

private:
    friend class RegistrarNameSession;

    struct Pending final {
        std::optional<onchain::rpc::client::Result> result;
    };

    ReadSession(
        onchain::rpc::client::Client& client,
        evm::contract::Call call,
        core::Hash256 node,
        Method method,
        Block block,
        transport::Options options) noexcept;

    [[nodiscard]] auto dispatch(std::string_view method, std::string_view params, Phase next)
        -> std::expected<std::optional<Observation>, ReadFailure>;

    onchain::rpc::client::Client& m_client;
    evm::contract::Call m_call;
    core::Hash256 m_node;
    Method m_method;
    Block m_block;
    transport::Options m_options;
    Phase m_phase{Phase::Ready};
    std::shared_ptr<Pending> m_pending{};
    Record m_record{RegistryRecord{}};
};

/** @brief Owning standalone reverse registrar observation, not a primary name. */
struct RegistrarNameObservation final {
    evm::contract::Call call;
    core::Address account;
    Block block;
    std::optional<std::string> name;
};

/**
 * @brief Read one explicit ENSIP-19 registrar's nameForAddr record.
 * @note Same chain, canonical block, lifetime, cancellation and drain contract
 * as ReadSession. At most three RPC requests; no discovery or fallback.
 * The caller authenticates deployment and provider. Empty name means absent.
 */
class RegistrarNameSession final {
public:
    [[nodiscard]] static auto create(
        onchain::rpc::client::Client& client,
        evm::contract::Target registrar,
        const core::Address& account,
        Block block,
        transport::Options options)
        -> std::expected<std::unique_ptr<RegistrarNameSession>, ReadFailure>;

    RegistrarNameSession(const RegistrarNameSession&) = delete;
    auto operator=(const RegistrarNameSession&) -> RegistrarNameSession& = delete;

    [[nodiscard]] auto advance()
        -> std::expected<std::optional<RegistrarNameObservation>, ReadFailure>;

    [[nodiscard]] auto phase() const noexcept -> Phase;

private:
    RegistrarNameSession(core::Address account, std::unique_ptr<ReadSession> read) noexcept;

    core::Address m_account;
    std::unique_ptr<ReadSession> m_read;
};

/** @brief Explicit ASCII policy selection for the composed read. */
enum class AsciiNameProfile {
    Alphanumeric,
    Extended
};

/** @brief Select a local ASCII policy or borrow a qualified ENS normalizer. */
using PrimaryNameProfile =
    std::variant<AsciiNameProfile, std::reference_wrapper<const basenames::NameNormalizer>>;

/** @brief Confirm an explicit standalone registrar name against native forward records.
 * @note Require same chain, block, account and exact prepared calldata in all
 * three observations. Reuse the selected canonical-name profile. Caller
 * authenticates both deployments and observation provenance; no fallback,
 * authorization or session issuance. Output retains registrar provenance.
 */
struct RegistrarPrimaryName final {
    evm::contract::Target registrar;
    PrimaryName primary;
};

[[nodiscard]] auto confirmRegistrarPrimaryName(
    evm::contract::Target registrar,
    evm::contract::Target registry,
    const core::Address& account,
    Block block,
    const RegistrarNameObservation& reverse,
    const Observation& forwardRegistry,
    const Observation& forwardAddress,
    const PrimaryNameProfile& profile,
    const crypto::KeccakProvider& provider)
    -> std::expected<RegistrarPrimaryName, ConfirmationFailure>;

/** @brief Local composed-session lifecycle or profile failure. */
enum class PrimaryReadError {
    InvalidProfile,
    InvalidState
};

/** @brief Preserve each underlying read or confirmation failure without flattening. */
using PrimaryReadFailure = std::variant<PrimaryReadError, ReadFailure, ConfirmationFailure>;

/** @brief Current record being acquired, or terminal lifecycle. */
enum class PrimaryReadPhase {
    ReverseRegistry,
    ReverseName,
    ForwardRegistry,
    ForwardAddress,
    Complete,
    Failed
};

/**
 * @brief Caller-driven acquisition and correlation of four native observations.
 * @note Reuse ReadSession for each record, with the same block, deadline and
 * cancellation. At most twelve RPC requests; no retries, fallback, implicit
 * normalization or writes. Borrow client exclusively and both providers for the
 * session lifetime; caller serializes callbacks and advances and drains accepted
 * I/O even after destruction. Providers must be deterministic for the session.
 * Caller authenticates deployment and provider; result is not identity proof.
 * Allocation and provider exceptions may propagate and terminate the session.
 */
class PrimaryNameSession final {
public:
    /** @brief Validate selection and prepare the initial read without dispatch. */
    [[nodiscard]] static auto create(
        onchain::rpc::client::Client& client,
        evm::contract::Target registry,
        const core::Address& account,
        Block block,
        transport::Options options,
        PrimaryNameProfile profile,
        const crypto::KeccakProvider& provider)
        -> std::expected<std::unique_ptr<PrimaryNameSession>, PrimaryReadFailure>;

    PrimaryNameSession(const PrimaryNameSession&) = delete;
    auto operator=(const PrimaryNameSession&) -> PrimaryNameSession& = delete;

    /** @brief Dispatch or consume one child step. Empty optional means pending. */
    [[nodiscard]] auto advance() -> std::expected<std::optional<PrimaryName>, PrimaryReadFailure>;

    /** @brief Inspect local lifecycle without I/O. */
    [[nodiscard]] auto phase() const noexcept -> PrimaryReadPhase;

private:
    PrimaryNameSession(
        onchain::rpc::client::Client& client,
        evm::contract::Target registry,
        core::Address account,
        Block block,
        transport::Options options,
        PrimaryNameProfile profile,
        const crypto::KeccakProvider& provider,
        std::unique_ptr<ReadSession> read);

    onchain::rpc::client::Client& m_client;
    evm::contract::Target m_registry;
    core::Address m_account;
    Block m_block;
    transport::Options m_options;
    PrimaryNameProfile m_profile;
    const crypto::KeccakProvider& m_provider;
    std::unique_ptr<ReadSession> m_read;
    std::vector<Observation> m_observations;
    PrimaryReadPhase m_phase{PrimaryReadPhase::ReverseRegistry};
};

/**
 * @brief Acquire and confirm an explicitly selected standalone reverse registrar name.
 * @note Three sequential child reads, at most nine RPC requests, with one
 * block, deadline and cancellation token. No implicit discovery or fallback.
 * Same exclusive client, provider lifetime, serialized advancement and drain
 * contract as PrimaryNameSession. Only a native forward record is accepted.
 * The caller authenticates deployments and provider; this is not identity proof.
 * Allocation and provider exceptions may propagate and terminate the session.
 */
class RegistrarPrimaryNameSession final {
public:
    /** @brief Validate both destinations and prepare the reverse read without I/O. */
    [[nodiscard]] static auto create(
        onchain::rpc::client::Client& client,
        evm::contract::Target registrar,
        evm::contract::Target registry,
        const core::Address& account,
        Block block,
        transport::Options options,
        PrimaryNameProfile profile,
        const crypto::KeccakProvider& provider)
        -> std::expected<std::unique_ptr<RegistrarPrimaryNameSession>, PrimaryReadFailure>;

    RegistrarPrimaryNameSession(const RegistrarPrimaryNameSession&) = delete;
    auto operator=(const RegistrarPrimaryNameSession&) -> RegistrarPrimaryNameSession& = delete;

    /** @brief Dispatch or consume one child step; empty optional means pending. */
    [[nodiscard]] auto advance()
        -> std::expected<std::optional<RegistrarPrimaryName>, PrimaryReadFailure>;

    /** @brief ReverseName, ForwardRegistry, ForwardAddress or a terminal phase. */
    [[nodiscard]] auto phase() const noexcept -> PrimaryReadPhase;

private:
    RegistrarPrimaryNameSession(
        onchain::rpc::client::Client& client,
        evm::contract::Target registrar,
        evm::contract::Target registry,
        core::Address account,
        Block block,
        transport::Options options,
        PrimaryNameProfile profile,
        const crypto::KeccakProvider& provider,
        std::unique_ptr<RegistrarNameSession> read) noexcept;

    onchain::rpc::client::Client& m_client;
    evm::contract::Target m_registrar;
    evm::contract::Target m_registry;
    core::Address m_account;
    Block m_block;
    transport::Options m_options;
    PrimaryNameProfile m_profile;
    const crypto::KeccakProvider& m_provider;
    std::unique_ptr<RegistrarNameSession> m_reverseRead;
    std::unique_ptr<ReadSession> m_forwardRead;
    std::optional<RegistrarNameObservation> m_reverse;
    std::optional<Observation> m_forwardRegistry;
    PrimaryReadPhase m_phase{PrimaryReadPhase::ReverseName};
};

}
