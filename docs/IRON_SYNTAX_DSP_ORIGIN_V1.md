# Pytyliki Iron Syntax audio-origin contract v1 - legacy

**Canonical syntax owner:** Pytyliki  
**Status:** DEPRECATED. The v1 schema is rejected by the current Reaper audio contract. Use [Iron Syntax audio-origin contract v2](IRON_SYNTAX_DSP_ORIGIN_V2.md).  
**Historical version:** `1.0.0`

The Reaper audio contract accepts Iron only as source-origin metadata after upstream syntax validation. The DSP engine does not parse Iron source, interpret its markers, or execute the AST.

The contract added to `integrations/reaper/audio_contract.rpr` validates schema, version, canonical owner, syntax-only status, record count bounds, and processing context. Only `offline_worker` is accepted. Audio-callback execution and external upload are rejected.

The Iron AST remains provenance metadata: it is not parsed as DSP source, and arbitrary AST records never become plugin operations, real-time commands, or audio callback actions. Separately, VentuSample now defines the explicit Sound Truth Duties v1 catalog in `docs/SOUND_TRUTH_DUTIES_V1.md`. That catalog maps its twenty named duties to reviewed C11 offline APIs and has its own Reaper control-contract fixture. The existence of that catalog does not make arbitrary Iron AST records executable. The Reaper integration workflow executes both contracts.

No DSP runtime or realtime path is introduced by this contract.
