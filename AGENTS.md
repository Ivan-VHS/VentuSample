# Repository-wide coding agreement

Write code that reads like careful, idiomatic work maintained by a person.

- Choose names that explain a value's role and a function's responsibility.
- Prefer direct control flow and small, cohesive functions over clever compression.
- Add an abstraction only when it removes real duplication or gives a concept a clear home.
- Keep comments for intent, constraints, trade-offs, and non-obvious decisions; do not narrate each line.
- Keep error handling explicit and close to the operation that can fail.
- Follow the conventions of the surrounding module instead of imposing a broad rewrite.
- Preserve observable behavior, public APIs, ABI, serialized formats, ordering, timing, numeric precision, threading, and UI behavior unless a task explicitly requires a change.
- Inspect callers and tests before changing a function or data shape.
- Do not mass-rename symbols, split files, or introduce generic frameworks merely to make code look different.
- Do not hand-edit generated, vendored, or fixture files unless their source of truth is also updated.
- Make focused changes, review the complete diff, and run the narrowest relevant tests plus the project test suite when practical.
- Format changed files with the repository's formatter; apply repository-wide formatting only in reviewed batches with a clean baseline and test coverage.

See `docs/HUMAN_CODE_STYLE.md` for the repository's full style and safety rules.

## Architectural naming

Apply [Infernal Style naming standard](docs/INFERNAL_NAMING_STANDARD.md) to code and repository structure. For every candidate rename, record the A/B/C alternatives, selected name, rationale, compatibility impact and verification. Preserve established language conventions, public contracts and repository-specific boundaries; do not rename for decoration.


## ASCII-first custom language input

- All first-party custom source syntax, identifiers and keywords intended for manual entry must use lower-case ASCII words and ordinary keyboard punctuation.
- Identifiers match [A-Za-z_][A-Za-z0-9_]*.
- Do not require Unicode math glyphs, Greek/Cyrillic identifiers, typographic arrows, emoji, combining marks, decorative punctuation or case-only keyword distinctions.
- UTF-8 remains valid in comments, strings, documentation and UI labels.
- Standard C/C++ and other implementation languages retain their normal grammars; this rule governs custom DSLs and source profiles.
- Update parser, grammar, formatter, editor highlighting, fixtures and integration contracts together when a syntax version changes.
