# VentuSample Reaper migration wave 1

**Target:** Reaper `.rpr`  
**Wave status:** partial source-parity slice added; pack-audit retirement remains blocked.

## Migrated source behavior

`automation/reaper/pack_parameter_guards.rpr` ports the primitive validation helpers used by `tools/ventusample_pack_audit.py`:

- integer range validation with exact integer-kind checks;
- finite real range validation;
- allow-list validation for enumerated metadata;
- bounded simple-filename validation that rejects path separators and common control whitespace.

The Reaper module operates on metadata values only. It never opens, modifies, uploads or plays WAV files.

## Remaining migration work

The complete v1 manifest schema validator, canonical report generation, SHA-256 sealing, file/JSON CLI workflow, C++ generator, Lua helpers and platform adapters are not yet ported. Filename validation still needs parity coverage for the full Unicode/control-character set before it can replace the Python helper. Existing implementations remain until differential and clean-host gates pass.
