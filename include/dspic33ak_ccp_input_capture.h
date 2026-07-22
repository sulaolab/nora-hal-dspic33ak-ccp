// SPDX-FileCopyrightText: 2026 SulaoLab
// SPDX-License-Identifier: MIT-0

#ifndef DSPIC33AK_CCP_INPUT_CAPTURE_H
#define DSPIC33AK_CCP_INPUT_CAPTURE_H

// dsPIC33AK CCP Input Capture HAL
//
// Provides a thin hardware abstraction for SCCP/MCCP Input Capture mode.
// The HAL configures a CCP instance, captures raw edge timestamps, and exposes
// them through polling or an ISR callback.
//
// The HAL does not calculate period, frequency, duty ratio, or sample-rate
// ratio. Those calculations belong to the application. PPS routing and
// peripheral clock configuration are also owned by the integrator. Do not use
// polling and callback delivery concurrently on the same instance.
//
#include <stdbool.h>
#include <stdint.h>

#define DSPIC33AK_CCP_DEV_AK512       (1)
#define DSPIC33AK_CCP_DEV_UNSUPPORTED (0)

/*
 * Unsupported-device stubs are forbidden by default. A multi-target
 * application that intentionally excludes this HAL at run time may explicitly
 * define DSPIC33AK_CCP_ICAP_ALLOW_UNSUPPORTED_STUBS.
 */
#if defined(__dsPIC33AK512MPS512__)
#define DSPIC33AK_CCP_DEVICE DSPIC33AK_CCP_DEV_AK512
#elif defined(__dsPIC33AK128MC106__)
#if defined(DSPIC33AK_CCP_ICAP_ALLOW_UNSUPPORTED_STUBS)
#define DSPIC33AK_CCP_DEVICE DSPIC33AK_CCP_DEV_UNSUPPORTED
#else
#error "dsPIC33AK128MC106 CCP Input Capture support is not implemented yet."
#endif
#elif defined(DSPIC33AK_CCP_ICAP_ALLOW_UNSUPPORTED_STUBS)
#define DSPIC33AK_CCP_DEVICE DSPIC33AK_CCP_DEV_UNSUPPORTED
#else
#error "This device is not supported by the dsPIC33AK CCP Input Capture HAL."
#endif

/** CCP instances in the public API namespace. */
typedef enum
{
    DSPIC33AK_CCP1 = 0,
    DSPIC33AK_CCP2,
    DSPIC33AK_CCP3,
    DSPIC33AK_CCP4,
    DSPIC33AK_CCP5,
    DSPIC33AK_CCP6,
    DSPIC33AK_CCP7,
    DSPIC33AK_CCP8,
    DSPIC33AK_CCP9,
    DSPIC33AK_CCP_INST_COUNT
} dspic33ak_ccp_inst_t;

/** API return status. */
typedef enum
{
    DSPIC33AK_CCP_OK = 0,
    DSPIC33AK_CCP_ERR_INSTANCE,
    DSPIC33AK_CCP_ERR_PARAM
} dspic33ak_ccp_status_t;

/** CCPxCON1.MOD encodings supported in Input Capture mode. */
typedef enum
{
    DSPIC33AK_CCP_EDGE_EVERY_RISING       = 0x1,
    DSPIC33AK_CCP_EDGE_EVERY_FALLING      = 0x2,
    DSPIC33AK_CCP_EDGE_EVERY_EDGE         = 0x3,
    DSPIC33AK_CCP_EDGE_EVERY_4TH_RISING   = 0x4,
    DSPIC33AK_CCP_EDGE_EVERY_16TH_RISING  = 0x5
} dspic33ak_ccp_edge_t;

/** CCPxCON2.ICS input-source encodings for dsPIC33AK512MPS512. */
typedef enum
{
    DSPIC33AK_CCP_SRC_PIN  = 0x0,
    DSPIC33AK_CCP_SRC_CMP1 = 0x1,
    DSPIC33AK_CCP_SRC_CMP2 = 0x2,
    DSPIC33AK_CCP_SRC_CMP3 = 0x3,
    DSPIC33AK_CCP_SRC_CLC1 = 0x4,
    DSPIC33AK_CCP_SRC_CLC2 = 0x5,
    DSPIC33AK_CCP_SRC_CLC3 = 0x6,
    DSPIC33AK_CCP_SRC_CLC4 = 0x7
} dspic33ak_ccp_src_t;

/**
 * Supported CCPxCON1.CLKSEL time-base clock encodings.
 *
 * CLKSEL = 0x1 is Clock Generator 13 in the dsPIC33AK512MPS512 DFP 1.3.185
 * and the family data sheet clock-peripheral allocation table. The Input
 * Capture prose's reference to CLKGEN12 is a data-sheet inconsistency.
 */
typedef enum
{
    DSPIC33AK_CCP_CLK_PERIPHERAL = 0x0,
    DSPIC33AK_CCP_CLK_CLKGEN13   = 0x1,
    DSPIC33AK_CCP_CLK_EXT_TCKI   = 0x7
} dspic33ak_ccp_clk_t;

/** CCPxCON1.TMRPS time-base prescaler encodings. */
typedef enum
{
    DSPIC33AK_CCP_PS_1  = 0x0,
    DSPIC33AK_CCP_PS_4  = 0x1,
    DSPIC33AK_CCP_PS_16 = 0x2,
    DSPIC33AK_CCP_PS_64 = 0x3
} dspic33ak_ccp_prescaler_t;

/**
 * Publicly supported CCPxCON1.OPS interrupt/capture-event postscalers.
 *
 * The encoded value is N-1: zero interrupts after every capture event, one
 * after every second event, and so on.
 */
typedef enum
{
    DSPIC33AK_CCP_IRQ_EVERY_EVENT = 0x0,
    DSPIC33AK_CCP_IRQ_EVERY_2ND   = 0x1,
    DSPIC33AK_CCP_IRQ_EVERY_4TH   = 0x3,
    DSPIC33AK_CCP_IRQ_EVERY_8TH   = 0x7,
    DSPIC33AK_CCP_IRQ_EVERY_16TH  = 0xF
} dspic33ak_ccp_irq_ops_t;

/** Input Capture configuration supplied to dspic33ak_ccp_icap_configure(). */
typedef struct
{
    dspic33ak_ccp_src_t       source;
    dspic33ak_ccp_edge_t      edge;
    dspic33ak_ccp_clk_t       clock;
    dspic33ak_ccp_prescaler_t prescaler;
    bool                      use_32bit;
    dspic33ak_ccp_irq_ops_t   irq_ops;
    bool                      irq_enable;
    uint8_t                   irq_priority;
    uint32_t                  timebase_src_hz;
} dspic33ak_ccp_icap_config_t;

/**
 * Capture callback type.
 *
 * Called in interrupt context once for each timestamp drained from the FIFO.
 * Keep callbacks short and non-blocking. The callback and polling paths must
 * not consume the same instance concurrently.
 */
typedef void (*dspic33ak_ccp_capture_cb_t)(dspic33ak_ccp_inst_t inst,
                                           uint32_t timestamp,
                                           void *user);

/**
 * Configure an instance for Input Capture.
 *
 * @param inst CCP instance.
 * @param cfg Non-NULL configuration. timebase_src_hz is the caller-supplied
 *        source frequency before prescaling; it is not measured by the HAL.
 * @return DSPIC33AK_CCP_OK, DSPIC33AK_CCP_ERR_INSTANCE, or
 *         DSPIC33AK_CCP_ERR_PARAM. Invalid parameters cause no register writes.
 *
 * Call before dspic33ak_ccp_icap_start(). The function disables the instance's
 * CPU interrupt, stops the module, drains stale captures, clears overflow and
 * interrupt state, then programs the module. It is not ISR-safe and must not
 * race another API call for the same instance.
 */
dspic33ak_ccp_status_t dspic33ak_ccp_icap_configure(
    dspic33ak_ccp_inst_t inst,
    const dspic33ak_ccp_icap_config_t *cfg);

/**
 * Register or clear an instance callback.
 *
 * @param inst CCP instance.
 * @param cb Callback, or NULL to discard captures handled by the ISR.
 * @param user Opaque value passed to cb.
 * @return DSPIC33AK_CCP_OK or DSPIC33AK_CCP_ERR_INSTANCE.
 *
 * Stop the instance, or protect this call with an application-owned critical
 * section, before changing a callback that an ISR may use. This API does not
 * provide atomic callback/user-pair replacement.
 */
dspic33ak_ccp_status_t dspic33ak_ccp_icap_set_callback(
    dspic33ak_ccp_inst_t inst,
    dspic33ak_ccp_capture_cb_t cb,
    void *user);

/**
 * Drain stale captures, clear status, and start an already configured module.
 *
 * @return DSPIC33AK_CCP_OK or DSPIC33AK_CCP_ERR_INSTANCE.
 * Not ISR-safe; serialise with other calls for the same instance.
 */
dspic33ak_ccp_status_t dspic33ak_ccp_icap_start(dspic33ak_ccp_inst_t inst);

/**
 * Stop capture without changing the saved configuration or callback.
 *
 * @return DSPIC33AK_CCP_OK or DSPIC33AK_CCP_ERR_INSTANCE.
 * Not ISR-safe; the CPU interrupt enable state is left unchanged.
 */
dspic33ak_ccp_status_t dspic33ak_ccp_icap_stop(dspic33ak_ccp_inst_t inst);

/**
 * Poll and remove one raw timestamp from the capture FIFO.
 *
 * @param inst CCP instance.
 * @param timestamp Non-NULL destination.
 * @return true when one value was read; false for no data or invalid input.
 *
 * Do not call for an instance whose ISR/callback path is active. A successful
 * read pops one FIFO entry. This function is not safe against a concurrent ISR
 * draining the same FIFO.
 */
bool dspic33ak_ccp_icap_read(dspic33ak_ccp_inst_t inst,
                             uint32_t *timestamp);

/**
 * Query the input-capture overflow flag.
 *
 * @param inst CCP instance.
 * @param clear Clear the flag after observing it.
 * @return true if captured data was lost because the FIFO overflowed; false if
 *         no overflow occurred or the instance is invalid.
 *
 * Clearing has a hardware side effect and must be serialised with other code
 * that manages the overflow flag.
 */
bool dspic33ak_ccp_icap_overflow(dspic33ak_ccp_inst_t inst, bool clear);

/**
 * Return the configured effective time-base tick frequency.
 *
 * The HAL does not read or verify the actual CLKGEN frequency. The result is
 * timebase_src_hz supplied at configure time divided by the selected
 * prescaler. Returns zero before configuration or for an invalid instance.
 */
uint32_t dspic33ak_ccp_icap_timebase_hz(dspic33ak_ccp_inst_t inst);

/**
 * Service one CCP Input Capture interrupt.
 *
 * Call only from the matching application-owned ISR, unless HAL vector
 * generation is enabled. It drains all FIFO entries, invokes the callback in
 * ISR context for each entry, and clears the CPU interrupt flag. With a NULL
 * callback, captured timestamps are deliberately discarded.
 */
void dspic33ak_ccp_icap_isr(dspic33ak_ccp_inst_t inst);

#endif /* DSPIC33AK_CCP_INPUT_CAPTURE_H */
