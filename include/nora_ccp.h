#ifndef NORA_CCP_H
#define NORA_CCP_H

// NORA CCP common types
//
// Types shared by every NORA HAL that drives an SCCP/MCCP instance: Input
// Capture (nora_ccp_input_capture.h) and Output Compare
// (nora_ccp_output_compare.h). One instance runs in one mode at a time. The
// mode-select field of the instance decides which HAL owns it, and the HALs do
// not arbitrate between each other: configuring an instance through one HAL
// takes it away from the other.
//
// This header is a module of its own (NORA CCP common HAL) so that each mode
// HAL depends on it, not on another mode HAL.
//
// SPDX-FileCopyrightText: 2026 SulaoLab
// SPDX-License-Identifier: MIT-0

/** CCP instances in the public API namespace. */
typedef enum
{
    NORA_CCP1 = 0,
    NORA_CCP2,
    NORA_CCP3,
    NORA_CCP4,
    NORA_CCP5,
    NORA_CCP6,
    NORA_CCP7,
    NORA_CCP8,
    NORA_CCP9,
    NORA_CCP_INST_COUNT
} nora_ccp_inst_t;

/** API return status. */
typedef enum
{
    NORA_CCP_OK = 0,
    NORA_CCP_ERR_INSTANCE,
    NORA_CCP_ERR_PARAM,
    /*
     * A posted register write did not complete in time. Only returned by calls
     * that update a time base clocked asynchronously to the CPU (an external or
     * generator clock with clock synchronisation off): the module then buffers
     * each write until the slow clock moves it, and a second write before that
     * would be lost. A stopped or absent clock is the usual cause. Nothing was
     * written when this status is returned.
     */
    NORA_CCP_ERR_BUSY
} nora_ccp_status_t;

/**
 * Supported CCPxCON1.CLKSEL time-base clock encodings.
 *
 * The active backend maps CLKSEL = 0x1 to Clock Generator 13. The Input
 * Capture prose's reference to CLKGEN12 is a data-sheet inconsistency.
 */
typedef enum
{
    NORA_CCP_CLK_PERIPHERAL = 0x0,
    NORA_CCP_CLK_CLKGEN13   = 0x1,
    NORA_CCP_CLK_EXT_TCKI   = 0x7
} nora_ccp_clk_t;

/** CCPxCON1.TMRPS time-base prescaler encodings. */
typedef enum
{
    NORA_CCP_PS_1  = 0x0,
    NORA_CCP_PS_4  = 0x1,
    NORA_CCP_PS_16 = 0x2,
    NORA_CCP_PS_64 = 0x3
} nora_ccp_prescaler_t;

#endif /* NORA_CCP_H */
