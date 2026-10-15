// SPDX-FileCopyrightText: 2026 SulaoLab
// SPDX-License-Identifier: MIT-0

/*
 * Unsupported-device path.
 *
 * The public header is device-neutral and always compiles; it is the backend
 * that reports every instance absent when the DFP does not declare the complete
 * CCP inventory. Built against fake_xc_no_ccp9, so no #error and no stub opt-in
 * macro is involved.
 */

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <xc.h>

#include "nora_ccp_input_capture.h"

#define DEFINE_CCP(n)                    \
    volatile uint32_t CCP##n##CON1;      \
    volatile uint32_t CCP##n##CON2;      \
    volatile uint32_t CCP##n##STAT;      \
    volatile uint32_t CCP##n##PR;        \
    volatile uint32_t CCP##n##BUF;       \
    volatile uint32_t CCP##n##TMR

DEFINE_CCP(1);
DEFINE_CCP(2);
DEFINE_CCP(3);
DEFINE_CCP(4);
DEFINE_CCP(5);
DEFINE_CCP(6);
DEFINE_CCP(7);
DEFINE_CCP(8);
DEFINE_CCP(9);

fake_irq_bank_t fake_IFS1;
fake_irq_bank_t fake_IFS3;
fake_irq_bank_t fake_IFS4;
fake_irq_bank_t fake_IEC1;
fake_irq_bank_t fake_IEC3;
fake_irq_bank_t fake_IEC4;
volatile uint32_t IPC6;
volatile uint32_t IPC7;
volatile uint32_t IPC15;
volatile uint32_t IPC16;

int main(void)
{
    const nora_ccp_icap_config_t config =
    {
        NORA_CCP_SRC_PIN,
        NORA_CCP_EDGE_EVERY_RISING,
        NORA_CCP_CLK_PERIPHERAL,
        NORA_CCP_PS_1,
        true,
        NORA_CCP_IRQ_EVERY_EVENT,
        false,
        4u,
        100000000u
    };
    uint32_t timestamp = 0u;

    CCP1CON1 = 0u;
    IEC1 = 0u;

    assert(nora_ccp_icap_configure(NORA_CCP1, &config) ==
           NORA_CCP_ERR_INSTANCE);
    assert(nora_ccp_icap_start(NORA_CCP1) == NORA_CCP_ERR_INSTANCE);
    assert(nora_ccp_icap_stop(NORA_CCP1) == NORA_CCP_ERR_INSTANCE);
    assert(!nora_ccp_icap_read(NORA_CCP1, &timestamp));
    assert(nora_ccp_icap_timebase_hz(NORA_CCP1) == 0u);

    /* Nothing was programmed on the way to those errors. */
    assert(CCP1CON1 == 0u);
    assert(IEC1 == 0u);

    return 0;
}
