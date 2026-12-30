# VentuSample module boundary

This directory is the reserved home for versioned, independently testable product modules.

## Current status

No installable module package is declared here yet. The presence of this directory satisfies the repository's documented structure; it is not evidence that a dynamic module loader or public plugin ABI is already implemented.

## Admission requirements

Before adding a module, define its versioned manifest, input/output schema, ownership and lifecycle contract. A module must not load executable content from untrusted archives, bypass package verification, or silently change audio-engine state. Keep DSP implementation in the established native audio engine unless a reviewed architecture decision explicitly changes that boundary.

Every module must include deterministic positive, negative and boundary tests, plus a reproducible test seed where randomized behavior is used. A module is not release-ready until the native/managed integration and packaging checks pass.
