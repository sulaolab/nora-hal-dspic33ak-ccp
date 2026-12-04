# nora-hal-dspic33ak-ccp

**NORA-HAL** — *Native On-chip Resource Assistant*

Independent open-source HAL; this is not an official Microchip software product.

Hardware abstraction package for dsPIC33AK SCCP/MCCP peripherals. It owns the
device-neutral CCP instance, status, clock, and prescaler contract, plus the
currently implemented Input Capture mode. Future CCP modes belong in this same
repository so their shared types and release stay atomic.

The Input Capture HAL provides raw timestamp capture through polling or a small
ISR callback helper. Applications retain ownership of board routing, clock
setup, and all measurement policy.

## Package contents

- `include/nora_ccp.h`: common contract shared by every CCP mode
- `include/nora_ccp_input_capture.h`: portable Input Capture API
- `src/nora_ccp_input_capture_dspic33ak.c`: dsPIC33AK Input Capture backend
- register-layer and hot-path headers for applications that need them

Existing integrations that copy headers manually must add `nora_ccp.h` to the
copied include set. The mode-specific public header now consumes that shared
contract from the same package; no sibling repository is required.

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

A device without the complete CCP1..CCP9 inventory is detected from the DFP's
own capability macros, not from a compiler part-name test, so the public header
stays device-neutral and always compiles. On such a device the backend builds
its unsupported path and every API reports that no CCP instance is available;
there is no opt-in macro and no compile-time error to suppress.

## Tested with

- Device: dsPIC33AK512MPS512, revision 1
- Compiler: MPLAB XC-DSC 3.31.01
- Device Family Pack: Microchip dsPIC33AK-MP_DFP 1.3.185
- Host tests: Visual Studio Build Tools on Windows
- Hardware capture: CCP1 and CCP2 at approximately 48 kHz

## Repository layout

~~~text
include/  common CCP contract, mode APIs, register definitions, hot-path helpers
src/      mode-specific HAL implementations
examples/ minimal polling and callback integrations
tests/    host-side validation and header-compilation checks
docs/     design and ownership boundaries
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

Alternatively, define `NORA_CCP_DSPIC33AK_DEFINE_CCP1_VECTOR=1` while
compiling the HAL source to let the HAL define only CCP1's vector.
`NORA_CCP_DSPIC33AK_DEFINE_VECTORS=1` hands the HAL all of them. Copy
`include/nora_ccp_input_capture_conf_dspic33ak.h_example` into the project as
`nora_ccp_input_capture_conf_dspic33ak.h` to keep those choices in one place;
the template itself is never compiled.

An application that owns the vector because it wants its own per-sample handling
can use the hot-path helpers in
`include/nora_ccp_input_capture_dspic33ak_fast.h` --- `nora_ccp_icap_read_hot()`
and `nora_ccp_icap_irq_clear_hot()` --- instead of reaching for the SFRs itself.
That header deliberately exposes XC-DSC SFRs and is not part of the portable
contract; it folds to direct register accesses only when the instance is a
compile-time literal, which is the case in a vector bound to one instance.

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

The host tests validate public-header self-containment with and without a part
macro, invalid-parameter handling, no writes for invalid configurations,
free-running synchronization, callback registration, overflow handling, timebase
calculation, and the unsupported-device path on a fake device header without the
complete CCP inventory. The example
build compiles both integration examples against a minimal test-only `xc.h`
SFR declaration layer; it does not replace target compilation with XC-DSC.

## Source and maintenance

The public headers and backend are synchronized without transformation from
the canonical Sonora development tree. See [MAINTAINERS.md](MAINTAINERS.md).

## License

MIT No Attribution License (MIT-0). See [LICENSE](LICENSE).
