// SPDX-FileCopyrightText: 2026 SulaoLab
// SPDX-License-Identifier: MIT-0

/*
 * Callback integration example.
 *
 * Configure PPS and the selected clock before calling
 * app_ccp_callback_init(). This example keeps vector ownership in the
 * application and forwards CCP1 to the HAL ISR helper.
 */

#include <stdbool.h>
#include <stdint.h>

#include "dspic33ak_ccp_input_capture.h"

#if defined(__XC16)
#define APP_CCP_ISR __attribute__((interrupt, no_auto_psv))
#else
#define APP_CCP_ISR
#endif

static volatile uint32_t s_previous_timestamp;
static volatile uint32_t s_period_ticks;
static volatile bool s_have_previous_timestamp;

static void on_capture(dspic33ak_ccp_inst_t instance,
                       uint32_t timestamp,
                       void *user)
{
    (void)instance;
    (void)user;

    if (s_have_previous_timestamp) {
        s_period_ticks = timestamp - s_previous_timestamp;
    }
    s_previous_timestamp = timestamp;
    s_have_previous_timestamp = true;
}

void app_ccp_callback_init(void)
{
    const dspic33ak_ccp_icap_config_t config = {
        .source          = DSPIC33AK_CCP_SRC_PIN,
        .edge            = DSPIC33AK_CCP_EDGE_EVERY_RISING,
        .clock           = DSPIC33AK_CCP_CLK_PERIPHERAL,
        .prescaler       = DSPIC33AK_CCP_PS_1,
        .use_32bit       = true,
        .irq_ops         = DSPIC33AK_CCP_IRQ_EVERY_EVENT,
        .irq_enable      = true,
        .irq_priority    = 4u,
        .timebase_src_hz = 100000000u
    };

    (void)dspic33ak_ccp_icap_set_callback(DSPIC33AK_CCP1,
                                           on_capture,
                                           NULL);
    (void)dspic33ak_ccp_icap_configure(DSPIC33AK_CCP1, &config);
    (void)dspic33ak_ccp_icap_start(DSPIC33AK_CCP1);
}

void APP_CCP_ISR _CCP1Interrupt(void)
{
    dspic33ak_ccp_icap_isr(DSPIC33AK_CCP1);
}

uint32_t app_ccp_callback_period_ticks(void)
{
    return s_period_ticks;
}
