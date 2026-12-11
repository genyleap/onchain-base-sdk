# Brand direction

Owner direction (2026-12-11): align public documentation and visual presentation with the Base ecosystem. Use https://brand.base.org/ and https://bds.base.org/docs/brand as authoritative references.

## Positioning

Display name: Onchain SDK for Base. Repository slug: onchain-base-sdk. Describe the project as an independent, community-developed native C++26 SDK for Base and EVM-compatible networks. Do not claim official Base ownership, endorsement, partnership or affiliation. Genyleap remains the maintainer and copyright attribution where applicable.

## Visual design

Use Base Blue (#0000FF), black, white and the official neutral ramp. Reserve blue for primary emphasis, use restrained monochrome layouts, generous consistent margins, grid alignment, and accessible light/dark contrast. No gradients or decorative distortion of Base identifiers. Use Base Sans and Base Mono only where the license and distribution terms permit; otherwise use suitable system sans-serif and monospace fallbacks.

Use original vector assets from the official brand kit only where authorized; do not redraw, recolor, distort, invent a wordmark or construct an unapproved official sub-brand/partnership lockup. Confirm asset provenance and rights before bundling. Brand assets and website dependencies must remain outside the SDK core.

## Public API naming decision

The owner approved removing Genyleap from consumer-facing usage. Use neutral module prefix onchain, namespace onchain, preserving OnchainBaseSdk CMake package and OnchainBaseSdk::Core target; network-specific API under onchain.base / onchain::base. This is an intentional pre-release breaking naming change. Do not delete factual authorship or license attribution.

Sources: https://brand.base.org/core-identifiers, https://brand.base.org/color, https://brand.base.org/typography, https://brand.base.org/messaging, https://brand.base.org/partnerships.
