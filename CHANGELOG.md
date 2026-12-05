# Changelog

## Unreleased

New:

- `nora_ccp.h`, the common device-neutral contract for all CCP modes.
- `NORA_CCP_ERR_BUSY` in the common status contract. No currently published
  Input Capture API returns it; it reserves the result used by future
  asynchronous-clock operations.
- `nora_ccp_dspic33ak_timer_now()` in `nora_ccp_input_capture_dspic33ak_fast.h`,
  the instance's current time-base count (CCPxTMR), so a consumer can measure
  "now minus the last captured edge" on the capture's own counter.

Changed:

- The package now owns both the common CCP contract and Input Capture mode.
  There is no sibling-repository dependency; future CCP modes extend this
  repository.
- Integrations that previously copied only the Input Capture headers must now
  also copy `include/nora_ccp.h`, which those headers include.

## v2.0.0

Breaking: the published surface adopts the fleet-wide NORA HAL naming
convention.

- `dspic33ak_ccp_input_capture.h` -> `nora_ccp_input_capture.h` (portable API)
- `dspic33ak_ccp_input_capture_reg.h` ->
  `nora_ccp_input_capture_dspic33ak_reg.h` (register layer)
- `dspic33ak_ccp_input_capture.c` -> `nora_ccp_input_capture_dspic33ak.c`
  (backend)
- API prefix `dspic33ak_ccp_` / `DSPIC33AK_CCP_` -> `nora_ccp_` / `NORA_CCP_`.
  The register-layer field macros keep their `DSPIC33AK_CCP_` names: they name
  dsPIC33AK register fields, not HAL concepts.

New:

- `nora_ccp_input_capture_dspic33ak_fast.h`, hot-path helpers
  (`nora_ccp_icap_read_hot()`, `nora_ccp_icap_irq_clear_hot()`) for an
  application that owns the vector and wants its own per-sample handling.
- `nora_ccp_input_capture_conf_dspic33ak.h_example`, a project configuration
  template for the vector-ownership options.
- `nora_ccp_icap_irq_clear()`, the portable twin of the hot-path flag clear.

Changed:

- Unsupported devices are detected from the DFP's own capability macros instead
  of a compiler part-name test. The public header is device-neutral and always
  compiles; the backend builds its unsupported path by itself. The
  `DSPIC33AK_CCP_ICAP_ALLOW_UNSUPPORTED_STUBS` opt-in is gone, and so is the
  `#error`.
- Interrupt flag and enable bits are written through the DFP bit aliases rather
  than by read-modify-writing the shared IFSx / IECx word.

## v1.0.0

Initial public release.
