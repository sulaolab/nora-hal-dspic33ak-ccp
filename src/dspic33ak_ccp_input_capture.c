// SPDX-FileCopyrightText: 2026 SulaoLab
// SPDX-License-Identifier: MIT-0

// dsPIC33AK CCP Input Capture HAL
//
// Configures SCCP/MCCP instances for Input Capture and returns raw edge
// timestamps through polling or an ISR callback. Period, frequency, duty ratio,
// and sample-rate ratio calculations belong to the application. PPS routing
// and CLKGEN configuration also belong to the integrator.
//
// Register and interrupt facts: dsPIC33AK512MPS512 Family Data Sheet
// DS70005591, CCP chapter. The corresponding XC-DSC DFP declares the accessed
// SFRs as volatile uint32_t, matching the access width below.
//
#include <xc.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "dspic33ak_ccp_input_capture.h"
#include "dspic33ak_ccp_input_capture_reg.h"

#ifndef DSPIC33AK_CCP_ICAP_DEFINE_VECTORS
#define DSPIC33AK_CCP_ICAP_DEFINE_VECTORS (0)
#endif

#ifndef DSPIC33AK_CCP_ICAP_DEFINE_CCP1_VECTOR
#define DSPIC33AK_CCP_ICAP_DEFINE_CCP1_VECTOR DSPIC33AK_CCP_ICAP_DEFINE_VECTORS
#endif
#ifndef DSPIC33AK_CCP_ICAP_DEFINE_CCP2_VECTOR
#define DSPIC33AK_CCP_ICAP_DEFINE_CCP2_VECTOR DSPIC33AK_CCP_ICAP_DEFINE_VECTORS
#endif
#ifndef DSPIC33AK_CCP_ICAP_DEFINE_CCP3_VECTOR
#define DSPIC33AK_CCP_ICAP_DEFINE_CCP3_VECTOR DSPIC33AK_CCP_ICAP_DEFINE_VECTORS
#endif
#ifndef DSPIC33AK_CCP_ICAP_DEFINE_CCP4_VECTOR
#define DSPIC33AK_CCP_ICAP_DEFINE_CCP4_VECTOR DSPIC33AK_CCP_ICAP_DEFINE_VECTORS
#endif
#ifndef DSPIC33AK_CCP_ICAP_DEFINE_CCP5_VECTOR
#define DSPIC33AK_CCP_ICAP_DEFINE_CCP5_VECTOR DSPIC33AK_CCP_ICAP_DEFINE_VECTORS
#endif
#ifndef DSPIC33AK_CCP_ICAP_DEFINE_CCP6_VECTOR
#define DSPIC33AK_CCP_ICAP_DEFINE_CCP6_VECTOR DSPIC33AK_CCP_ICAP_DEFINE_VECTORS
#endif
#ifndef DSPIC33AK_CCP_ICAP_DEFINE_CCP7_VECTOR
#define DSPIC33AK_CCP_ICAP_DEFINE_CCP7_VECTOR DSPIC33AK_CCP_ICAP_DEFINE_VECTORS
#endif
#ifndef DSPIC33AK_CCP_ICAP_DEFINE_CCP8_VECTOR
#define DSPIC33AK_CCP_ICAP_DEFINE_CCP8_VECTOR DSPIC33AK_CCP_ICAP_DEFINE_VECTORS
#endif
#ifndef DSPIC33AK_CCP_ICAP_DEFINE_CCP9_VECTOR
#define DSPIC33AK_CCP_ICAP_DEFINE_CCP9_VECTOR DSPIC33AK_CCP_ICAP_DEFINE_VECTORS
#endif

static bool ccp_inst_in_enum_range(dspic33ak_ccp_inst_t inst)
{
    return (unsigned int)inst < (unsigned int)DSPIC33AK_CCP_INST_COUNT;
}

static bool ccp_inst_present_on_device(dspic33ak_ccp_inst_t inst)
{
#if DSPIC33AK_CCP_DEVICE == DSPIC33AK_CCP_DEV_AK512
    return ccp_inst_in_enum_range(inst);
#else
    (void)inst;
    return false;
#endif
}

#if DSPIC33AK_CCP_DEVICE == DSPIC33AK_CCP_DEV_AK512

typedef struct
{
    volatile uint32_t *con1;
    volatile uint32_t *con2;
    volatile uint32_t *stat;
    volatile uint32_t *pr;
    volatile uint32_t *buf;
    volatile uint32_t *ifs;
    uint32_t if_mask;
    volatile uint32_t *iec;
    uint32_t ie_mask;
    volatile uint32_t *ipc;
    uint32_t ip_mask;
    uint8_t ip_pos;
} ccp_dev_t;

static const ccp_dev_t s_ccp_dev[DSPIC33AK_CCP_INST_COUNT] =
{
    [DSPIC33AK_CCP1] = {&CCP1CON1, &CCP1CON2, &CCP1STAT, &CCP1PR, &CCP1BUF,
                         &IFS1, _IFS1_CCP1IF_MASK, &IEC1, _IEC1_CCP1IE_MASK,
                         &IPC6, _IPC6_CCP1IP_MASK, _IPC6_CCP1IP_POSITION},
    [DSPIC33AK_CCP2] = {&CCP2CON1, &CCP2CON2, &CCP2STAT, &CCP2PR, &CCP2BUF,
                         &IFS1, _IFS1_CCP2IF_MASK, &IEC1, _IEC1_CCP2IE_MASK,
                         &IPC6, _IPC6_CCP2IP_MASK, _IPC6_CCP2IP_POSITION},
    [DSPIC33AK_CCP3] = {&CCP3CON1, &CCP3CON2, &CCP3STAT, &CCP3PR, &CCP3BUF,
                         &IFS1, _IFS1_CCP3IF_MASK, &IEC1, _IEC1_CCP3IE_MASK,
                         &IPC7, _IPC7_CCP3IP_MASK, _IPC7_CCP3IP_POSITION},
    [DSPIC33AK_CCP4] = {&CCP4CON1, &CCP4CON2, &CCP4STAT, &CCP4PR, &CCP4BUF,
                         &IFS1, _IFS1_CCP4IF_MASK, &IEC1, _IEC1_CCP4IE_MASK,
                         &IPC7, _IPC7_CCP4IP_MASK, _IPC7_CCP4IP_POSITION},
    [DSPIC33AK_CCP5] = {&CCP5CON1, &CCP5CON2, &CCP5STAT, &CCP5PR, &CCP5BUF,
                         &IFS3, _IFS3_CCP5IF_MASK, &IEC3, _IEC3_CCP5IE_MASK,
                         &IPC15, _IPC15_CCP5IP_MASK, _IPC15_CCP5IP_POSITION},
    [DSPIC33AK_CCP6] = {&CCP6CON1, &CCP6CON2, &CCP6STAT, &CCP6PR, &CCP6BUF,
                         &IFS4, _IFS4_CCP6IF_MASK, &IEC4, _IEC4_CCP6IE_MASK,
                         &IPC16, _IPC16_CCP6IP_MASK, _IPC16_CCP6IP_POSITION},
    [DSPIC33AK_CCP7] = {&CCP7CON1, &CCP7CON2, &CCP7STAT, &CCP7PR, &CCP7BUF,
                         &IFS4, _IFS4_CCP7IF_MASK, &IEC4, _IEC4_CCP7IE_MASK,
                         &IPC16, _IPC16_CCP7IP_MASK, _IPC16_CCP7IP_POSITION},
    [DSPIC33AK_CCP8] = {&CCP8CON1, &CCP8CON2, &CCP8STAT, &CCP8PR, &CCP8BUF,
                         &IFS4, _IFS4_CCP8IF_MASK, &IEC4, _IEC4_CCP8IE_MASK,
                         &IPC16, _IPC16_CCP8IP_MASK, _IPC16_CCP8IP_POSITION},
    [DSPIC33AK_CCP9] = {&CCP9CON1, &CCP9CON2, &CCP9STAT, &CCP9PR, &CCP9BUF,
                         &IFS4, _IFS4_CCP9IF_MASK, &IEC4, _IEC4_CCP9IE_MASK,
                         &IPC16, _IPC16_CCP9IP_MASK, _IPC16_CCP9IP_POSITION}
};

static dspic33ak_ccp_capture_cb_t s_callback[DSPIC33AK_CCP_INST_COUNT];
static void *s_callback_user[DSPIC33AK_CCP_INST_COUNT];
static uint32_t s_configured_timebase_hz[DSPIC33AK_CCP_INST_COUNT];

static bool ccp_edge_supported(dspic33ak_ccp_edge_t edge)
{
    return edge == DSPIC33AK_CCP_EDGE_EVERY_RISING ||
           edge == DSPIC33AK_CCP_EDGE_EVERY_FALLING ||
           edge == DSPIC33AK_CCP_EDGE_EVERY_EDGE ||
           edge == DSPIC33AK_CCP_EDGE_EVERY_4TH_RISING ||
           edge == DSPIC33AK_CCP_EDGE_EVERY_16TH_RISING;
}

static bool ccp_source_supported(dspic33ak_ccp_src_t source)
{
    return (unsigned int)source <= (unsigned int)DSPIC33AK_CCP_SRC_CLC4;
}

static bool ccp_clock_supported(dspic33ak_ccp_clk_t clock)
{
    return clock == DSPIC33AK_CCP_CLK_PERIPHERAL ||
           clock == DSPIC33AK_CCP_CLK_CLKGEN13 ||
           clock == DSPIC33AK_CCP_CLK_EXT_TCKI;
}

static bool ccp_prescaler_supported(dspic33ak_ccp_prescaler_t prescaler)
{
    return prescaler == DSPIC33AK_CCP_PS_1 ||
           prescaler == DSPIC33AK_CCP_PS_4 ||
           prescaler == DSPIC33AK_CCP_PS_16 ||
           prescaler == DSPIC33AK_CCP_PS_64;
}

static bool ccp_irq_ops_supported(dspic33ak_ccp_irq_ops_t irq_ops)
{
    return irq_ops == DSPIC33AK_CCP_IRQ_EVERY_EVENT ||
           irq_ops == DSPIC33AK_CCP_IRQ_EVERY_2ND ||
           irq_ops == DSPIC33AK_CCP_IRQ_EVERY_4TH ||
           irq_ops == DSPIC33AK_CCP_IRQ_EVERY_8TH ||
           irq_ops == DSPIC33AK_CCP_IRQ_EVERY_16TH;
}

static bool ccp_config_valid(const dspic33ak_ccp_icap_config_t *config)
{
    if (config == NULL ||
        !ccp_edge_supported(config->edge) ||
        !ccp_source_supported(config->source) ||
        !ccp_clock_supported(config->clock) ||
        !ccp_prescaler_supported(config->prescaler) ||
        !ccp_irq_ops_supported(config->irq_ops) ||
        config->irq_priority > 7u ||
        (config->irq_enable && config->irq_priority == 0u) ||
        config->timebase_src_hz == 0u)
    {
        return false;
    }

    return true;
}

static uint32_t ccp_prescaler_divisor(dspic33ak_ccp_prescaler_t prescaler)
{
    switch (prescaler)
    {
        case DSPIC33AK_CCP_PS_4:
            return 4u;
        case DSPIC33AK_CCP_PS_16:
            return 16u;
        case DSPIC33AK_CCP_PS_64:
            return 64u;
        case DSPIC33AK_CCP_PS_1:
        default:
            return 1u;
    }
}

static void ccp_icap_drain_fifo(const ccp_dev_t *device,
                                dspic33ak_ccp_inst_t inst,
                                bool dispatch_callbacks)
{
    while ((*device->stat & DSPIC33AK_CCP_STAT_ICBNE) != 0u)
    {
        const uint32_t timestamp = *device->buf;
        if (dispatch_callbacks && s_callback[inst] != NULL)
        {
            s_callback[inst](inst, timestamp, s_callback_user[inst]);
        }
    }
}

dspic33ak_ccp_status_t dspic33ak_ccp_icap_configure(
    dspic33ak_ccp_inst_t inst,
    const dspic33ak_ccp_icap_config_t *config)
{
    if (!ccp_inst_in_enum_range(inst) || !ccp_inst_present_on_device(inst))
    {
        return DSPIC33AK_CCP_ERR_INSTANCE;
    }
    if (!ccp_config_valid(config))
    {
        return DSPIC33AK_CCP_ERR_PARAM;
    }

    const ccp_dev_t *device = &s_ccp_dev[inst];

    /* Stop interrupt delivery and the module before touching capture state. */
    *device->iec &= ~device->ie_mask;
    dspic33ak_ccp_reg_clear(device->con1, DSPIC33AK_CCP_CON1_ON);
    ccp_icap_drain_fifo(device, inst, false);
    dspic33ak_ccp_reg_clear(device->stat, DSPIC33AK_CCP_STAT_ICOV);
    *device->ifs &= ~device->if_mask;

    *device->con1 = 0u;
    *device->con2 = 0u;

    dspic33ak_ccp_reg_set(device->con1, DSPIC33AK_CCP_CON1_CCSEL);
    dspic33ak_ccp_reg_set_or_clear(device->con1,
                                   DSPIC33AK_CCP_CON1_T32,
                                   config->use_32bit);
    dspic33ak_ccp_reg_write_field(device->con1,
                                  DSPIC33AK_CCP_CON1_MOD_MASK,
                                  DSPIC33AK_CCP_CON1_MOD_POS,
                                  (uint32_t)config->edge);
    dspic33ak_ccp_reg_write_field(device->con1,
                                  DSPIC33AK_CCP_CON1_TMRPS_MASK,
                                  DSPIC33AK_CCP_CON1_TMRPS_POS,
                                  (uint32_t)config->prescaler);
    dspic33ak_ccp_reg_write_field(device->con1,
                                  DSPIC33AK_CCP_CON1_CLKSEL_MASK,
                                  DSPIC33AK_CCP_CON1_CLKSEL_POS,
                                  (uint32_t)config->clock);
    dspic33ak_ccp_reg_write_field(device->con1,
                                  DSPIC33AK_CCP_CON1_SYNC_MASK,
                                  DSPIC33AK_CCP_CON1_SYNC_POS,
                                  DSPIC33AK_CCP_SYNC_FREE_RUNNING);
    dspic33ak_ccp_reg_write_field(device->con1,
                                  DSPIC33AK_CCP_CON1_OPS_MASK,
                                  DSPIC33AK_CCP_CON1_OPS_POS,
                                  (uint32_t)config->irq_ops);
    dspic33ak_ccp_reg_write_field(device->con2,
                                  DSPIC33AK_CCP_CON2_ICS_MASK,
                                  DSPIC33AK_CCP_CON2_ICS_POS,
                                  (uint32_t)config->source);
    *device->pr = UINT32_MAX;

    *device->ipc = (*device->ipc & ~device->ip_mask) |
                   (((uint32_t)config->irq_priority << device->ip_pos) &
                    device->ip_mask);

    s_configured_timebase_hz[inst] =
        config->timebase_src_hz / ccp_prescaler_divisor(config->prescaler);

    if (config->irq_enable)
    {
        *device->iec |= device->ie_mask;
    }

    return DSPIC33AK_CCP_OK;
}

dspic33ak_ccp_status_t dspic33ak_ccp_icap_set_callback(
    dspic33ak_ccp_inst_t inst,
    dspic33ak_ccp_capture_cb_t callback,
    void *user)
{
    if (!ccp_inst_in_enum_range(inst) || !ccp_inst_present_on_device(inst))
    {
        return DSPIC33AK_CCP_ERR_INSTANCE;
    }

    s_callback[inst] = callback;
    s_callback_user[inst] = user;
    return DSPIC33AK_CCP_OK;
}

dspic33ak_ccp_status_t dspic33ak_ccp_icap_start(dspic33ak_ccp_inst_t inst)
{
    if (!ccp_inst_in_enum_range(inst) || !ccp_inst_present_on_device(inst))
    {
        return DSPIC33AK_CCP_ERR_INSTANCE;
    }

    const ccp_dev_t *device = &s_ccp_dev[inst];
    ccp_icap_drain_fifo(device, inst, false);
    dspic33ak_ccp_reg_clear(device->stat, DSPIC33AK_CCP_STAT_ICOV);
    *device->ifs &= ~device->if_mask;
    dspic33ak_ccp_reg_set(device->con1, DSPIC33AK_CCP_CON1_ON);
    return DSPIC33AK_CCP_OK;
}

dspic33ak_ccp_status_t dspic33ak_ccp_icap_stop(dspic33ak_ccp_inst_t inst)
{
    if (!ccp_inst_in_enum_range(inst) || !ccp_inst_present_on_device(inst))
    {
        return DSPIC33AK_CCP_ERR_INSTANCE;
    }

    dspic33ak_ccp_reg_clear(s_ccp_dev[inst].con1, DSPIC33AK_CCP_CON1_ON);
    return DSPIC33AK_CCP_OK;
}

bool dspic33ak_ccp_icap_read(dspic33ak_ccp_inst_t inst, uint32_t *timestamp)
{
    if (!ccp_inst_in_enum_range(inst) ||
        !ccp_inst_present_on_device(inst) ||
        timestamp == NULL)
    {
        return false;
    }

    const ccp_dev_t *device = &s_ccp_dev[inst];
    if ((*device->stat & DSPIC33AK_CCP_STAT_ICBNE) == 0u)
    {
        return false;
    }

    *timestamp = *device->buf;
    return true;
}

bool dspic33ak_ccp_icap_overflow(dspic33ak_ccp_inst_t inst, bool clear)
{
    if (!ccp_inst_in_enum_range(inst) || !ccp_inst_present_on_device(inst))
    {
        return false;
    }

    const ccp_dev_t *device = &s_ccp_dev[inst];
    const bool overflowed =
        (*device->stat & DSPIC33AK_CCP_STAT_ICOV) != 0u;
    if (clear && overflowed)
    {
        dspic33ak_ccp_reg_clear(device->stat, DSPIC33AK_CCP_STAT_ICOV);
    }
    return overflowed;
}

uint32_t dspic33ak_ccp_icap_timebase_hz(dspic33ak_ccp_inst_t inst)
{
    if (!ccp_inst_in_enum_range(inst) || !ccp_inst_present_on_device(inst))
    {
        return 0u;
    }
    return s_configured_timebase_hz[inst];
}

void dspic33ak_ccp_icap_isr(dspic33ak_ccp_inst_t inst)
{
    if (!ccp_inst_in_enum_range(inst) || !ccp_inst_present_on_device(inst))
    {
        return;
    }

    const ccp_dev_t *device = &s_ccp_dev[inst];
    ccp_icap_drain_fifo(device, inst, true);
    *device->ifs &= ~device->if_mask;
}

#if DSPIC33AK_CCP_ICAP_DEFINE_CCP1_VECTOR
void __attribute__((interrupt, no_auto_psv)) _CCP1Interrupt(void)
{
    dspic33ak_ccp_icap_isr(DSPIC33AK_CCP1);
}
#endif
#if DSPIC33AK_CCP_ICAP_DEFINE_CCP2_VECTOR
void __attribute__((interrupt, no_auto_psv)) _CCP2Interrupt(void)
{
    dspic33ak_ccp_icap_isr(DSPIC33AK_CCP2);
}
#endif
#if DSPIC33AK_CCP_ICAP_DEFINE_CCP3_VECTOR
void __attribute__((interrupt, no_auto_psv)) _CCP3Interrupt(void)
{
    dspic33ak_ccp_icap_isr(DSPIC33AK_CCP3);
}
#endif
#if DSPIC33AK_CCP_ICAP_DEFINE_CCP4_VECTOR
void __attribute__((interrupt, no_auto_psv)) _CCP4Interrupt(void)
{
    dspic33ak_ccp_icap_isr(DSPIC33AK_CCP4);
}
#endif
#if DSPIC33AK_CCP_ICAP_DEFINE_CCP5_VECTOR
void __attribute__((interrupt, no_auto_psv)) _CCP5Interrupt(void)
{
    dspic33ak_ccp_icap_isr(DSPIC33AK_CCP5);
}
#endif
#if DSPIC33AK_CCP_ICAP_DEFINE_CCP6_VECTOR
void __attribute__((interrupt, no_auto_psv)) _CCP6Interrupt(void)
{
    dspic33ak_ccp_icap_isr(DSPIC33AK_CCP6);
}
#endif
#if DSPIC33AK_CCP_ICAP_DEFINE_CCP7_VECTOR
void __attribute__((interrupt, no_auto_psv)) _CCP7Interrupt(void)
{
    dspic33ak_ccp_icap_isr(DSPIC33AK_CCP7);
}
#endif
#if DSPIC33AK_CCP_ICAP_DEFINE_CCP8_VECTOR
void __attribute__((interrupt, no_auto_psv)) _CCP8Interrupt(void)
{
    dspic33ak_ccp_icap_isr(DSPIC33AK_CCP8);
}
#endif
#if DSPIC33AK_CCP_ICAP_DEFINE_CCP9_VECTOR
void __attribute__((interrupt, no_auto_psv)) _CCP9Interrupt(void)
{
    dspic33ak_ccp_icap_isr(DSPIC33AK_CCP9);
}
#endif

#else

dspic33ak_ccp_status_t dspic33ak_ccp_icap_configure(
    dspic33ak_ccp_inst_t inst,
    const dspic33ak_ccp_icap_config_t *config)
{
    (void)config;
    (void)ccp_inst_in_enum_range(inst);
    (void)ccp_inst_present_on_device(inst);
    return DSPIC33AK_CCP_ERR_INSTANCE;
}

dspic33ak_ccp_status_t dspic33ak_ccp_icap_set_callback(
    dspic33ak_ccp_inst_t inst,
    dspic33ak_ccp_capture_cb_t callback,
    void *user)
{
    (void)callback;
    (void)user;
    (void)ccp_inst_in_enum_range(inst);
    (void)ccp_inst_present_on_device(inst);
    return DSPIC33AK_CCP_ERR_INSTANCE;
}

dspic33ak_ccp_status_t dspic33ak_ccp_icap_start(dspic33ak_ccp_inst_t inst)
{
    (void)ccp_inst_in_enum_range(inst);
    (void)ccp_inst_present_on_device(inst);
    return DSPIC33AK_CCP_ERR_INSTANCE;
}

dspic33ak_ccp_status_t dspic33ak_ccp_icap_stop(dspic33ak_ccp_inst_t inst)
{
    (void)ccp_inst_in_enum_range(inst);
    (void)ccp_inst_present_on_device(inst);
    return DSPIC33AK_CCP_ERR_INSTANCE;
}

bool dspic33ak_ccp_icap_read(dspic33ak_ccp_inst_t inst, uint32_t *timestamp)
{
    (void)timestamp;
    (void)ccp_inst_in_enum_range(inst);
    (void)ccp_inst_present_on_device(inst);
    return false;
}

bool dspic33ak_ccp_icap_overflow(dspic33ak_ccp_inst_t inst, bool clear)
{
    (void)clear;
    (void)ccp_inst_in_enum_range(inst);
    (void)ccp_inst_present_on_device(inst);
    return false;
}

uint32_t dspic33ak_ccp_icap_timebase_hz(dspic33ak_ccp_inst_t inst)
{
    (void)ccp_inst_in_enum_range(inst);
    (void)ccp_inst_present_on_device(inst);
    return 0u;
}

void dspic33ak_ccp_icap_isr(dspic33ak_ccp_inst_t inst)
{
    (void)ccp_inst_in_enum_range(inst);
    (void)ccp_inst_present_on_device(inst);
}

#endif
