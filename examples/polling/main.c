// SPDX-FileCopyrightText: 2026 SulaoLab
// SPDX-License-Identifier: MIT-0

/*
 * Polling integration example.
 *
 * Configure PPS and the selected clock before calling
 * app_ccp_polling_init(). The application owns those board-specific steps.
 */

#include <stdbool.h>
#include <stdint.h>

#include "dspic33ak_ccp_input_capture.h"

static uint32_t s_previous_timestamp;
static uint32_t s_period_ticks;
static bool s_have_previous_timestamp;

void app_ccp_polling_init(void)
{
    const dspic33ak_ccp_icap_config_t config = {
        .source          = DSPIC33AK_CCP_SRC_PIN,
        .edge            = DSPIC33AK_CCP_EDGE_EVERY_RISING,
        .clock           = DSPIC33AK_CCP_CLK_PERIPHERAL,
        .prescaler       = DSPIC33AK_CCP_PS_1,
        .use_32bit       = true,
        .irq_ops         = DSPIC33AK_CCP_IRQ_EVERY_EVENT,
        .irq_enable      = false,
        .irq_priority    = 0u,
        .timebase_src_hz = 100000000u
    };

    (void)dspic33ak_ccp_icap_configure(DSPIC33AK_CCP1, &config);
    (void)dspic33ak_ccp_icap_start(DSPIC33AK_CCP1);
}

void app_ccp_polling_service(void)
{
    uint32_t timestamp;

    if (!dspic33ak_ccp_icap_read(DSPIC33AK_CCP1, &timestamp)) {
        return;
    }

    if (s_have_previous_timestamp) {
        s_period_ticks = timestamp - s_previous_timestamp;
    }
    s_previous_timestamp = timestamp;
    s_have_previous_timestamp = true;
}

uint32_t app_ccp_polling_period_ticks(void)
{
    return s_period_ticks;
}
