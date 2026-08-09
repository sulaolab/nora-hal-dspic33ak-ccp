# Architecture

## Goal

This project is a thin, reusable HAL for dsPIC33AK SCCP/MCCP Input Capture. It
turns capture edges into raw timer timestamps without choosing what those
timestamps mean to an application.

~~~text
Application
    |
    |  configures board-specific routing and the selected clock
    v
CCP Input Capture HAL
    |
    |  configures and services the CCP peripheral
    v
dsPIC33AK SFRs
~~~

## Ownership boundary

| Application owns | HAL owns |
| --- | --- |
| PPS pin routing | CCP Input Capture configuration |
| peripheral-clock or CLKGEN configuration | free-running time-base setup |
| timestamp interpretation | capture FIFO draining |
| period/frequency/rate estimation | overflow-flag access |
| filtering, servo, and control policy | polling access and ISR callback helper |
| interrupt-vector policy, unless an opt-in vector macro is used | per-instance interrupt enable and flag handling, including the flag clear an application-owned ISR needs |

The boundary keeps the HAL independent of a board, an audio codec, generated
configuration tools, and a framework. A caller supplies `timebase_src_hz`
because only the application knows which clock was configured.

## Capture lifecycle

~~~text
configure
    |
    +-- disable CCP interrupt delivery
    +-- stop module
    +-- drain old FIFO entries and clear status
    +-- program source, edge, clock, prescaler, postscaler
    +-- program SYNC = 11111 and leave TRIGEN = 0
    |
start
    |
    +-- drain stale FIFO entries
    +-- clear overflow and CPU interrupt flag
    +-- enable the module
    |
poll one timestamp  OR  ISR drains FIFO and calls the callback
~~~

Invalid configuration is rejected before the HAL changes a register. This is
important when a shared application keeps another capture channel active.

## Delivery models

Use one delivery model per CCP instance.

### Polling

The application repeatedly calls `nora_ccp_icap_read()`. This is suitable
when the application can service the FIFO often enough for its input rate.

### Callback

The application registers a callback and forwards the matching CCP interrupt to
`nora_ccp_icap_isr()`, or explicitly opts into a HAL-owned vector. The
ISR drains every queued timestamp before it clears the CPU interrupt flag.
Callbacks execute in interrupt context and must not block.

Mixing polling with callback/ISR delivery on one instance would make two
consumers race to remove FIFO values, so it is not supported.

### Application-owned ISR without a callback

There is a third legitimate shape, and it is why `nora_ccp_icap_irq_clear()`
exists: an application that owns the vector because it wants its own per-sample
handling — no callback indirection, no bounds check per entry — and therefore
drains the FIFO itself with `nora_ccp_icap_read()`. That ISR still has to clear
the CPU interrupt flag. Before this entry point it had to write the `IFSx` SFR
directly, which is the whole reason application files ended up including `<xc.h>`
and the backend register header. Keeping the flag write inside the HAL is what
lets an application file stay on the public header alone.

## Device support

The public header is device-neutral: it declares the same API for every part and
compiles even for one with no CCP inventory at all. It contains no device
whitelist and no `#error`, so adding a part is not a public-header edit.

The capability decision lives in the backend, and it is keyed on what the DFP
header actually provides rather than on a device name — `CCP9CON1` together with
the `_IFS4_CCP9IF_MASK` / `_IEC4_CCP9IE_MASK` / `_IPC16_CCP9IP_MASK` bit
definitions. On a part that fails that test every entry point still **exists**
and reports "no instance available"; nothing is compiled out of the API surface,
only out of the register access behind it. The host test suite holds that
promise from both sides: one stage compiles the public header for a CCP-less
part, and another compiles the backend against a CCP9-less `xc.h` and calls
every entry point, so a call that only exists inside the full-inventory branch
shows up there as a link error.

## Synchronization and clock-source choices

The HAL sets `SYNC[4:0] = 11111` with `TRIGEN = 0`. This is the Input Capture
free-running mode and prevents an unconfigured sync source from holding the
timer at zero.

`CLKSEL = 001` is named `NORA_CCP_CLK_CLKGEN13`. The Input Capture prose
in the family data sheet calls it CLKGEN12, but the device clock-peripheral
allocation table and XC-DSC DFP 1.3.185 identify CCP's source as CLKGEN13. The
HAL follows those device-specific sources.

