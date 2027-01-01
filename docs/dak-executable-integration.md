# DAK executable integration — VentuSample

**Role:** `audio-render-worker-package`  
**Target:** `wasm32-wasip1` · **ABI:** `dak-wasi-v1` · **Format:** DAKEXE 1.0

## Contribution boundary

- Input: Deterministic audio-generation job manifest
- Input: Local render inputs explicitly preopened by the host
- Output: Portable offline render worker module
- Output: Versioned render result and reproducibility metadata

## Host and trust policy

- Verify the complete container and payload hash before any deployment or execution decision.
- SHA-256 is an integrity check, not evidence of publisher identity.
- Grant only explicitly preopened, least-privilege WASI capabilities.
- Never embed or execute PE/ELF/Mach-O images as DAKEXE v1 payloads.

The canonical format, packer and verifier live in [DAK/formats/dak-exec](https://github.com/Ivan-VHS/DAK/tree/main/formats/dak-exec). The adapter described here is an integration contract; it does not claim that the native runtime integration is already complete.
