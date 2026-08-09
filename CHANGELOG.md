# Changelog

## Unreleased

### Changed (breaking)

- The public API is renamed to the NORA-HAL namespace: `dspic33ak_ccp_` →
  `nora_ccp_`, `DSPIC33AK_CCP` → `NORA_CCP`. There are **no compatibility
  aliases**; a consumer renames its call sites. The chip name survives only in
  implementation file names (`..._dspic33ak.c`, `..._dspic33ak_reg.h`) and in
  backend-private identifiers.
- `include/` is gone. The public header is published flat into `src/` beside its
  backend, matching the sibling NORA-HAL repositories and the upstream module
  folder. Headers are still included by bare name, so only the include path
  changes.
- Device selection left the public header. The device whitelist and its `#error`s
  are removed, and `DSPIC33AK_CCP_ICAP_ALLOW_UNSUPPORTED_STUBS` no longer exists —
  a `conf.h` or build that defines it can drop it. The public header is now
  device-neutral and compiles for a part with no CCP inventory. The capability
  test moved into the backend, keyed on the DFP macros `CCP9CON1`,
  `_IFS4_CCP9IF_MASK`, `_IEC4_CCP9IE_MASK` and `_IPC16_CCP9IP_MASK`. On a part
  that fails it, every entry point still exists and reports "no instance
  available".

### Added

- `nora_ccp_icap_irq_clear()` — clears one instance's CPU interrupt flag, for an
  application that owns the vector and drains the FIFO itself with
  `nora_ccp_icap_read()`. Such an ISR previously had to write `IFSx` directly,
  which forced application files to include `<xc.h>` and the backend register
  header. `nora_ccp_icap_isr()` already does this at the end of its drain.
- `src/nora_ccp_input_capture_dspic33ak_fast.h` — hot-path static inlines.
- Two host-test stages: the public header compiled for a CCP-less part
  (`tests/test_header_ak128.c`), and the backend compiled against a CCP9-less
  `xc.h` with every entry point called (`tests/test_unsupported.c`).

### Changed (internal)

- The backend writes the DFP's `_CCPnIF` / `_CCPnIE` bit aliases instead of
  per-instance `IFSx`/`IECx` pointer-and-mask tables.
- `src/` and `tests/` are now a published snapshot of the audio-board project
  that runs these sources on hardware, rather than an independently edited tree.
  See [docs/nora_migration.md](docs/nora_migration.md).

### Known issue

- The host test suite stops at the `test_validation` stage, and the examples build
  fails the same way: `tests/fake_xc/xc.h` defines the `_IFSx_CCPnIF_MASK`
  capability macros but not the bare `_CCPnIF` / `_CCPnIE` bit-alias lvalues the
  code now writes. This reproduces identically in the upstream tree and is fixed
  there, not here. Target compilation with XC-DSC against the real DFP is
  unaffected.

## v1.0.0

Initial public release.
