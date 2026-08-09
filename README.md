# nora-hal-dspic33ak-ccp-input-capture

**NORA-HAL** — *Native On-chip Resource Assistant*

Independent open-source project.

This is not an official Microchip software product.

Thin hardware abstraction layer for dsPIC33AK SCCP/MCCP Input Capture — part of
**NORA-HAL**, a HAL family whose public API is namespaced `nora_*` / `NORA_*`. It
provides raw timestamp capture through polling or a small ISR callback helper.
Applications retain ownership of board routing, clock setup, and all measurement policy.

> **This repository is a published snapshot, not the development tree.** Every
> file under `src/` is byte-identical to its counterpart in the audio-board
> project that runs these sources on hardware, and `tests/` is that project's
> test suite. Fixes flow *into* here from that validated tree — see
> [docs/nora_migration.md](docs/nora_migration.md).
>
> **One exception, 2026-08-09 — since converged.** Documentation and comment
> corrections under `src/` were made here first, ahead of the audio-board upstream.
> **No executable code changed.** They have since been merged into that upstream
> tree, so nothing here is ahead of it any more and the direction above holds
> without exception. The files, the corrections, and the upstream commit are listed
> in [docs/nora_migration.md](docs/nora_migration.md).

## Naming

The public API is `nora_*` / `NORA_*`. It replaces the `dspic33ak_*` /
`DSPIC33AK_*` namespace this repository used before 2026-08, and **there are no
compatibility aliases** — a consumer moving to this version renames its call
sites. The **public** namespace migration is textual: `dspic33ak_ccp_` → `nora_ccp_`,
`DSPIC33AK_CCP` → `NORA_CCP`. It is not a tree-wide substitution — backend-private
names deliberately retain the silicon tag, as below.

The chip name survives in exactly two places, both deliberate:

* **Implementation file names** carry a backend tag:
  `nora_ccp_input_capture_dspic33ak.c` is the dsPIC33AK backend of the
  processor-neutral `nora_ccp_input_capture.h`. A second processor would add
  `nora_ccp_input_capture_<tag>.c` beside it, not a second header.
* **Backend-private identifiers** inside those files (register-layer macros and
  statics), which no caller sees.

The tag is `_dspic33ak`, the device family this backend actually drives — not
`_dspic33a`, which is the *core* family name (dsPIC33A) and one level too
coarse. A dsPIC33CK backend would be tagged `_dspic33ck`: a different silicon
family (dsPIC33**C**), and never abbreviated to `_dspic33c`.

## Features

- Input Capture on dsPIC33AK SCCP/MCCP peripherals
- 16-bit and 32-bit timestamps
- rising, falling, both-edge, every-fourth-rising, and every-sixteenth-rising capture modes
- capture-event interrupt postscaler
- polling API
- ISR callback helper
- FIFO overflow detection

This HAL intentionally does not provide:

- PWM or Output Compare
- a general timer API
- frequency, period, duty-cycle, or sample-rate calculations
- PPS configuration
- CLKGEN configuration or clock-frequency verification
- DMA

## Supported device

Currently supported:

- dsPIC33AK512MPS512 (CCP1 through CCP9)

> **Changed in the NORA refresh.** Device selection moved out of the public
> header. There is no longer a device whitelist that stops the build with
> `#error`, and `DSPIC33AK_CCP_ICAP_ALLOW_UNSUPPORTED_STUBS` is **gone** — a
> `conf.h` or build that defines it can simply drop it.
>
> The public header is now device-neutral: it compiles for any part, including one
> with no CCP inventory at all. The capability test lives in the backend, keyed on
> what the DFP header actually provides
> (`CCP9CON1` plus the `_IFS4_CCP9IF_MASK` / `_IEC4_CCP9IE_MASK` /
> `_IPC16_CCP9IP_MASK` bit definitions). On a part that fails that test every
> entry point still **exists** and reports "no instance available", which is what
> a multi-target application needed the opt-in macro for. `tests/test_unsupported.c`
> compiles the backend against a CCP9-less `xc.h` to hold that promise: an entry
> point that exists only inside the full-inventory branch shows up there as a link
> error.
>
> `dsPIC33AK128MC106` is still not implemented — it is now simply a part the
> capability test rejects, rather than a name spelled out in a `#error`.

## Tested with

- Device: dsPIC33AK512MPS512, revision 1
- Compiler: MPLAB XC-DSC 3.31.01
- Device Family Pack: Microchip dsPIC33AK-MP_DFP 1.3.185
- Host tests: Visual Studio Build Tools on Windows
- Hardware capture: CCP1 and CCP2 at approximately 48 kHz

## Repository layout

~~~text
src/      public API, backend, register layer, hot-path inlines, config example
examples/ minimal polling and callback integrations
tests/    host-side validation and header-compilation checks
docs/     design and ownership boundaries
~~~

`include/` is gone: the public header now sits in `src/` beside its backend, which
matches the nine sibling NORA-HAL repositories and the upstream module folder this
snapshot is published from. Headers are included by bare name, so a consumer only
changes the include path.

`src/` contents:

~~~text
nora_ccp_input_capture.h                        public API, processor-neutral
nora_ccp_input_capture_dspic33ak.c              dsPIC33AK backend
nora_ccp_input_capture_dspic33ak_reg.h          register layer (backend-private)
nora_ccp_input_capture_dspic33ak_fast.h         hot-path static inlines
nora_ccp_input_capture_conf_dspic33ak.h_example vector-ownership config template
README.md                                       the upstream module README
~~~

## Integration

The application prepares hardware outside the HAL, then uses the HAL for raw
capture delivery.

~~~text
Configure PPS
      |
Configure CLKGEN or the peripheral clock
      |
Configure HAL
      |
Start capture
      |
Read raw timestamps
~~~

1. Route the desired signal to the selected ICx input with PPS.
2. Prepare the selected peripheral clock source.
3. Call `nora_ccp_icap_configure()`.
4. Select exactly one delivery model for an instance: polling or callback.
5. Call `nora_ccp_icap_start()`.
6. Calculate period, frequency, filtering, or rate control in application code.

The HAL does not measure the clock. `timebase_src_hz` is supplied by the
application, and `nora_ccp_icap_timebase_hz()` returns that value divided
by the selected prescaler.

## Polling example

Call this after the application has configured PPS and the selected clock. The
complete source is in [examples/polling](examples/polling/main.c).

~~~c
const nora_ccp_icap_config_t cfg = {
    .source          = NORA_CCP_SRC_PIN,
    .edge            = NORA_CCP_EDGE_EVERY_RISING,
    .clock           = NORA_CCP_CLK_PERIPHERAL,
    .prescaler       = NORA_CCP_PS_1,
    .use_32bit       = true,
    .irq_ops         = NORA_CCP_IRQ_EVERY_EVENT,
    .irq_enable      = false,
    .irq_priority    = 0u,
    .timebase_src_hz = 100000000u,
};

(void)nora_ccp_icap_configure(NORA_CCP1, &cfg);
(void)nora_ccp_icap_start(NORA_CCP1);
~~~

Read a timestamp with `nora_ccp_icap_read()`. Unsigned subtraction of two
32-bit timestamps gives the elapsed tick count across one timer wrap.

## Callback example

The complete source is in [examples/callback](examples/callback/main.c). By
default, interrupt vectors belong to the application. The application defines
the vector and forwards it to the HAL helper:

~~~c
void __attribute__((interrupt, no_auto_psv)) _CCP1Interrupt(void)
{
    nora_ccp_icap_isr(NORA_CCP1);
}
~~~

Alternatively, define `NORA_CCP_ICAP_DEFINE_CCP1_VECTOR=1` while
compiling the HAL source to let the HAL define only CCP1's vector. Global and
per-instance vector options are documented in the public header.

Callbacks run in interrupt context. They must be short, non-blocking, and must
not share an instance with the polling path.

## Architecture

~~~text
Application
    |
    +-- PPS routing, clock setup, rate calculation, filtering, control policy
    |
CCP Input Capture HAL
    |
    +-- CCP configuration, timestamp capture, FIFO handling, ISR helper
    |
SFRs
~~~

More detail is in [docs/architecture.md](docs/architecture.md).

## Timing and clock notes

For Input Capture, the HAL explicitly programs:

~~~text
CCPxCON1.SYNC[4:0] = 11111
CCPxCON1.TRIGEN    = 0
~~~

This selects the free-running Input Capture time base and avoids depending on
the reset value or an unconfigured synchronization source.

The family data sheet's Input Capture prose refers to CLKGEN12 for
`CLKSEL = 001`, while its clock-peripheral allocation table and XC-DSC DFP
1.3.185 identify that encoding as CLKGEN13. This HAL follows the device
allocation table and DFP, so `NORA_CCP_CLK_CLKGEN13` is the public name.

## Test and example builds

On Windows with Visual Studio Build Tools installed:

~~~powershell
pwsh -NoProfile -File .\tests\run_host_tests.ps1
pwsh -NoProfile -File .\examples\build_examples.ps1
~~~

The host tests validate public-header self-containment, invalid-parameter
handling, no writes for invalid configurations, free-running synchronization,
callback registration, overflow handling, and timebase calculation. Two stages
were added in the NORA refresh: the public header must compile for a part with no
CCP inventory (`test_header_ak128.c`), and the backend compiled against a
CCP9-less `xc.h` must report unavailable from every entry point
(`test_unsupported.c`). The example build compiles both integration examples
against a minimal test-only `xc.h` SFR declaration layer; it does not replace
target compilation with XC-DSC.

> **Known failure, inherited from upstream and deliberately not patched here.**
> The suite currently stops at the `test_validation` stage: `tests/fake_xc/xc.h`
> defines the `_IFSx_CCPnIF_MASK` capability macros but not the bare `_CCPnIF` /
> `_CCPnIE` bit-alias lvalues that the backend and `..._fast.h` now write, so the
> compile fails with `C2065: '_CCP1IF': undeclared identifier`. The fake header
> was not updated when this code moved onto DFP bit aliases. The two header stages
> before it pass. It reproduces identically in the upstream tree, which is where
> the fix belongs; patching it here would fork the test suite. The examples build
> hits the same gap for the same reason. Target compilation with XC-DSC against the
> real DFP is unaffected — the aliases exist there, and that is the configuration
> the hardware evidence comes from.

## License

MIT No Attribution License (MIT-0). See [LICENSE](LICENSE).
