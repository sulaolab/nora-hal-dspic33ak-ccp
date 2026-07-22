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
| interrupt-vector policy, unless an opt-in vector macro is used | per-instance interrupt enable and flag handling |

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

The application repeatedly calls `dspic33ak_ccp_icap_read()`. This is suitable
when the application can service the FIFO often enough for its input rate.

### Callback

The application registers a callback and forwards the matching CCP interrupt to
`dspic33ak_ccp_icap_isr()`, or explicitly opts into a HAL-owned vector. The
ISR drains every queued timestamp before it clears the CPU interrupt flag.
Callbacks execute in interrupt context and must not block.

Mixing polling with callback/ISR delivery on one instance would make two
consumers race to remove FIFO values, so it is not supported.

## Synchronization and clock-source choices

The HAL sets `SYNC[4:0] = 11111` with `TRIGEN = 0`. This is the Input Capture
free-running mode and prevents an unconfigured sync source from holding the
timer at zero.

`CLKSEL = 001` is named `DSPIC33AK_CCP_CLK_CLKGEN13`. The Input Capture prose
in the family data sheet calls it CLKGEN12, but the device clock-peripheral
allocation table and XC-DSC DFP 1.3.185 identify CCP's source as CLKGEN13. The
HAL follows those device-specific sources.

