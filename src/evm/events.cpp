module;

#include <array>
#include <cstddef>
#include <expected>
#include <optional>

module onchain.evm.events;

import onchain.core;

namespace onchain::evm::events {

BlockCursor::BlockCursor(const BlockHeader& anchor) noexcept
{
    m_history.front() = anchor;
}

auto BlockCursor::start(const BlockHeader& anchor) noexcept
    -> std::expected<BlockCursor, CursorError>
{
    if (anchor.position.chainId == core::UInt256{}) {
        return std::unexpected{CursorError::InvalidChain};
    }
    return BlockCursor{anchor};
}

auto BlockCursor::observe(const BlockHeader& header) noexcept
    -> std::expected<Observation, CursorError>
{
    if (m_failure) {
        return std::unexpected{CursorError::RecoveryRequired};
    }
    const auto fail = [this](CursorError error) -> std::expected<Observation, CursorError> {
        m_failure = error;
        return std::unexpected{error};
    };
    const auto& current = *m_history[m_size - 1];
    if (header.position.chainId != current.position.chainId) {
        return fail(CursorError::ChainMismatch);
    }
    if (header.position.number < m_history.front()->position.number) {
        return fail(CursorError::HistoryUnavailable);
    }
    for (std::size_t index{}; index < m_size; ++index) {
        const auto& known = *m_history[index];
        if (header.position.number == known.position.number) {
            if (header == known) {
                return Observation::Duplicate;
            }
            return fail(
                header.position.hash == known.position.hash ? CursorError::ConflictingHeader
                                                            : CursorError::Fork);
        }
        if (header.position.hash == known.position.hash) {
            return fail(CursorError::ConflictingHeader);
        }
    }
    // All retained heights are contiguous, and older heights were rejected.
    // Subtraction after the ordering check avoids overflow at UINT64_MAX.
    if (header.position.number <= current.position.number ||
        header.position.number - current.position.number != 1) {
        return fail(CursorError::Gap);
    }
    if (header.parentHash != current.position.hash) {
        return fail(CursorError::Fork);
    }
    if (m_size == m_history.size()) {
        for (std::size_t index{1}; index < m_size; ++index) {
            m_history[index - 1] = m_history[index];
        }
        --m_size;
    }
    m_history[m_size++] = header;
    return Observation::Advanced;
}

auto BlockCursor::rewind(const BlockPosition& ancestor) noexcept
    -> std::expected<std::size_t, CursorError>
{
    if (ancestor.chainId != m_history.front()->position.chainId) {
        return std::unexpected{CursorError::ChainMismatch};
    }
    for (std::size_t index{}; index < m_size; ++index) {
        if (m_history[index]->position == ancestor) {
            const auto removed = m_size - index - 1;
            for (std::size_t discarded = index + 1; discarded < m_size; ++discarded) {
                m_history[discarded].reset();
            }
            m_size = index + 1;
            m_failure.reset();
            return removed;
        }
    }
    return std::unexpected{CursorError::HistoryUnavailable};
}

auto BlockCursor::tip() const noexcept -> BlockHeader
{
    return *m_history[m_size - 1];
}

auto BlockCursor::oldest() const noexcept -> BlockPosition
{
    return m_history.front()->position;
}

auto BlockCursor::size() const noexcept -> std::size_t
{
    return m_size;
}

auto BlockCursor::failure() const noexcept -> std::optional<CursorError>
{
    return m_failure;
}

}
