// SPDX-FileCopyrightText: 2026 SulaoLab
// SPDX-License-Identifier: MIT-0

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <xc.h>

#include "dspic33ak_ccp_input_capture.h"
#include "dspic33ak_ccp_input_capture_reg.h"

#define DEFINE_CCP(n)                    \
    volatile uint32_t CCP##n##CON1;      \
    volatile uint32_t CCP##n##CON2;      \
    volatile uint32_t CCP##n##STAT;      \
    volatile uint32_t CCP##n##PR;        \
    volatile uint32_t CCP##n##BUF

DEFINE_CCP(1);
DEFINE_CCP(2);
DEFINE_CCP(3);
DEFINE_CCP(4);
DEFINE_CCP(5);
DEFINE_CCP(6);
DEFINE_CCP(7);
DEFINE_CCP(8);
DEFINE_CCP(9);

volatile uint32_t IFS1;
volatile uint32_t IFS3;
volatile uint32_t IFS4;
volatile uint32_t IEC1;
volatile uint32_t IEC3;
volatile uint32_t IEC4;
volatile uint32_t IPC6;
volatile uint32_t IPC7;
volatile uint32_t IPC15;
volatile uint32_t IPC16;

static dspic33ak_ccp_icap_config_t valid_config(void)
{
    const dspic33ak_ccp_icap_config_t config =
    {
        DSPIC33AK_CCP_SRC_PIN,
        DSPIC33AK_CCP_EDGE_EVERY_RISING,
        DSPIC33AK_CCP_CLK_PERIPHERAL,
        DSPIC33AK_CCP_PS_4,
        true,
        DSPIC33AK_CCP_IRQ_EVERY_EVENT,
        true,
        4u,
        100000000u
    };
    return config;
}

static void capture_callback(dspic33ak_ccp_inst_t inst,
                             uint32_t timestamp,
                             void *user)
{
    (void)inst;
    (void)timestamp;
    (void)user;
}

static void assert_invalid_without_write(dspic33ak_ccp_icap_config_t *config)
{
    CCP1CON1 = 0xA5A5A5A5u;
    CCP1CON2 = 0x5A5A5A5Au;
    CCP1PR = 0x12345678u;
    IEC1 = 0xABCDEF01u;
    assert(dspic33ak_ccp_icap_configure(DSPIC33AK_CCP1, config) ==
           DSPIC33AK_CCP_ERR_PARAM);
    assert(CCP1CON1 == 0xA5A5A5A5u);
    assert(CCP1CON2 == 0x5A5A5A5Au);
    assert(CCP1PR == 0x12345678u);
    assert(IEC1 == 0xABCDEF01u);
}

int main(void)
{
    dspic33ak_ccp_icap_config_t config = valid_config();

    CCP1CON1 = 0u;
    CCP1CON2 = 0u;
    CCP1STAT = 0u;
    CCP1PR = 0u;
    IFS1 = UINT32_MAX;
    IEC1 = 0u;
    IPC6 = 0u;

    assert(dspic33ak_ccp_icap_configure(DSPIC33AK_CCP1, &config) ==
           DSPIC33AK_CCP_OK);
    assert((CCP1CON1 & DSPIC33AK_CCP_CON1_ON) == 0u);
    assert((CCP1CON1 & DSPIC33AK_CCP_CON1_CCSEL) != 0u);
    assert(((CCP1CON1 & DSPIC33AK_CCP_CON1_SYNC_MASK) >>
            DSPIC33AK_CCP_CON1_SYNC_POS) ==
           DSPIC33AK_CCP_SYNC_FREE_RUNNING);
    assert((CCP1CON1 & DSPIC33AK_CCP_CON1_TRIGEN) == 0u);
    assert(CCP1PR == UINT32_MAX);
    assert(dspic33ak_ccp_icap_timebase_hz(DSPIC33AK_CCP1) == 25000000u);
    assert((IEC1 & _IEC1_CCP1IE_MASK) != 0u);

    assert(dspic33ak_ccp_icap_set_callback(DSPIC33AK_CCP1,
                                            capture_callback,
                                            &config) == DSPIC33AK_CCP_OK);
    assert(dspic33ak_ccp_icap_set_callback(DSPIC33AK_CCP1,
                                            NULL,
                                            NULL) == DSPIC33AK_CCP_OK);

    CCP1STAT |= DSPIC33AK_CCP_STAT_ICOV;
    assert(dspic33ak_ccp_icap_overflow(DSPIC33AK_CCP1, false));
    assert((CCP1STAT & DSPIC33AK_CCP_STAT_ICOV) != 0u);
    assert(dspic33ak_ccp_icap_overflow(DSPIC33AK_CCP1, true));
    assert((CCP1STAT & DSPIC33AK_CCP_STAT_ICOV) == 0u);

    assert(dspic33ak_ccp_icap_configure(DSPIC33AK_CCP1, NULL) ==
           DSPIC33AK_CCP_ERR_PARAM);

    config = valid_config();
    config.irq_priority = 0u;
    assert_invalid_without_write(&config);
    config = valid_config();
    config.irq_priority = 8u;
    assert_invalid_without_write(&config);
    config = valid_config();
    config.edge = (dspic33ak_ccp_edge_t)0x6;
    assert_invalid_without_write(&config);
    config = valid_config();
    config.source = (dspic33ak_ccp_src_t)0x8;
    assert_invalid_without_write(&config);
    config = valid_config();
    config.clock = (dspic33ak_ccp_clk_t)0x2;
    assert_invalid_without_write(&config);
    config = valid_config();
    config.prescaler = (dspic33ak_ccp_prescaler_t)0x4;
    assert_invalid_without_write(&config);
    config = valid_config();
    config.irq_ops = (dspic33ak_ccp_irq_ops_t)0x2;
    assert_invalid_without_write(&config);
    config = valid_config();
    config.timebase_src_hz = 0u;
    assert_invalid_without_write(&config);

    config = valid_config();
    assert(dspic33ak_ccp_icap_configure(
               (dspic33ak_ccp_inst_t)DSPIC33AK_CCP_INST_COUNT,
               &config) == DSPIC33AK_CCP_ERR_INSTANCE);
    assert(dspic33ak_ccp_icap_start(
               (dspic33ak_ccp_inst_t)DSPIC33AK_CCP_INST_COUNT) ==
           DSPIC33AK_CCP_ERR_INSTANCE);

    return 0;
}
