// SPDX-FileCopyrightText: 2026 SulaoLab
// SPDX-License-Identifier: MIT-0

#ifndef TEST_FAKE_XC_H
#define TEST_FAKE_XC_H

#include <stdint.h>

/*
 * Host stand-in for the XC-DSC device header, shaped like the real DFP where the
 * HAL depends on that shape:
 *
 *   - Each SFR name is BOTH an object and a macro that expands to itself, because
 *     the backend gates on `defined(CCP9CON1)` to decide whether the device has
 *     the complete CCP1..CCP9 inventory. An `extern` declaration alone is not a
 *     macro, so without the self-define the host build silently compiles the
 *     unsupported-device stub and every call returns an error.
 *   - IFSx / IECx are unions, so the word name and the `_CCPnIF` / `_CCPnIE` bit
 *     aliases address the same storage exactly as they do on the device. The HAL
 *     writes single flag bits through the aliases and never read-modify-writes
 *     the shared word.
 */

#define DECLARE_CCP(n)                     \
    extern volatile uint32_t CCP##n##CON1; \
    extern volatile uint32_t CCP##n##CON2; \
    extern volatile uint32_t CCP##n##STAT; \
    extern volatile uint32_t CCP##n##PR;   \
    extern volatile uint32_t CCP##n##BUF;  \
    extern volatile uint32_t CCP##n##TMR

DECLARE_CCP(1);
DECLARE_CCP(2);
DECLARE_CCP(3);
DECLARE_CCP(4);
DECLARE_CCP(5);
DECLARE_CCP(6);
DECLARE_CCP(7);
DECLARE_CCP(8);
DECLARE_CCP(9);

#define CCP1CON1 CCP1CON1
#define CCP1CON2 CCP1CON2
#define CCP1STAT CCP1STAT
#define CCP1PR   CCP1PR
#define CCP1BUF  CCP1BUF
#define CCP1TMR  CCP1TMR
#define CCP2CON1 CCP2CON1
#define CCP2CON2 CCP2CON2
#define CCP2STAT CCP2STAT
#define CCP2PR   CCP2PR
#define CCP2BUF  CCP2BUF
#define CCP2TMR  CCP2TMR
#define CCP3CON1 CCP3CON1
#define CCP3CON2 CCP3CON2
#define CCP3STAT CCP3STAT
#define CCP3PR   CCP3PR
#define CCP3BUF  CCP3BUF
#define CCP3TMR  CCP3TMR
#define CCP4CON1 CCP4CON1
#define CCP4CON2 CCP4CON2
#define CCP4STAT CCP4STAT
#define CCP4PR   CCP4PR
#define CCP4BUF  CCP4BUF
#define CCP4TMR  CCP4TMR
#define CCP5CON1 CCP5CON1
#define CCP5CON2 CCP5CON2
#define CCP5STAT CCP5STAT
#define CCP5PR   CCP5PR
#define CCP5BUF  CCP5BUF
#define CCP5TMR  CCP5TMR
#define CCP6CON1 CCP6CON1
#define CCP6CON2 CCP6CON2
#define CCP6STAT CCP6STAT
#define CCP6PR   CCP6PR
#define CCP6BUF  CCP6BUF
#define CCP6TMR  CCP6TMR
#define CCP7CON1 CCP7CON1
#define CCP7CON2 CCP7CON2
#define CCP7STAT CCP7STAT
#define CCP7PR   CCP7PR
#define CCP7BUF  CCP7BUF
#define CCP7TMR  CCP7TMR
#define CCP8CON1 CCP8CON1
#define CCP8CON2 CCP8CON2
#define CCP8STAT CCP8STAT
#define CCP8PR   CCP8PR
#define CCP8BUF  CCP8BUF
#define CCP8TMR  CCP8TMR
#define CCP9CON1 CCP9CON1
#define CCP9CON2 CCP9CON2
#define CCP9STAT CCP9STAT
#define CCP9PR   CCP9PR
#define CCP9BUF  CCP9BUF
#define CCP9TMR  CCP9TMR

/* Word / bit-alias overlay for the interrupt flag and enable banks. */
typedef union
{
    volatile uint32_t w;
    struct
    {
        volatile uint32_t b0 : 1;
        volatile uint32_t b1 : 1;
        volatile uint32_t b2 : 1;
        volatile uint32_t b3 : 1;
        volatile uint32_t b4 : 1;
        volatile uint32_t b5 : 1;
        volatile uint32_t b6 : 1;
        volatile uint32_t b7 : 1;
        volatile uint32_t b8 : 1;
        volatile uint32_t rest : 23;
    } b;
} fake_irq_bank_t;

extern fake_irq_bank_t fake_IFS1;
extern fake_irq_bank_t fake_IFS3;
extern fake_irq_bank_t fake_IFS4;
extern fake_irq_bank_t fake_IEC1;
extern fake_irq_bank_t fake_IEC3;
extern fake_irq_bank_t fake_IEC4;

#define IFS1 fake_IFS1.w
#define IFS3 fake_IFS3.w
#define IFS4 fake_IFS4.w
#define IEC1 fake_IEC1.w
#define IEC3 fake_IEC3.w
#define IEC4 fake_IEC4.w

extern volatile uint32_t IPC6;
extern volatile uint32_t IPC7;
extern volatile uint32_t IPC15;
extern volatile uint32_t IPC16;

#define _IFS1_CCP1IF_MASK (1UL << 0)
#define _IFS1_CCP2IF_MASK (1UL << 1)
#define _IFS1_CCP3IF_MASK (1UL << 2)
#define _IFS1_CCP4IF_MASK (1UL << 3)
#define _IFS3_CCP5IF_MASK (1UL << 4)
#define _IFS4_CCP6IF_MASK (1UL << 5)
#define _IFS4_CCP7IF_MASK (1UL << 6)
#define _IFS4_CCP8IF_MASK (1UL << 7)
#define _IFS4_CCP9IF_MASK (1UL << 8)

#define _IEC1_CCP1IE_MASK (1UL << 0)
#define _IEC1_CCP2IE_MASK (1UL << 1)
#define _IEC1_CCP3IE_MASK (1UL << 2)
#define _IEC1_CCP4IE_MASK (1UL << 3)
#define _IEC3_CCP5IE_MASK (1UL << 4)
#define _IEC4_CCP6IE_MASK (1UL << 5)
#define _IEC4_CCP7IE_MASK (1UL << 6)
#define _IEC4_CCP8IE_MASK (1UL << 7)
#define _IEC4_CCP9IE_MASK (1UL << 8)

#define _CCP1IF fake_IFS1.b.b0
#define _CCP2IF fake_IFS1.b.b1
#define _CCP3IF fake_IFS1.b.b2
#define _CCP4IF fake_IFS1.b.b3
#define _CCP5IF fake_IFS3.b.b4
#define _CCP6IF fake_IFS4.b.b5
#define _CCP7IF fake_IFS4.b.b6
#define _CCP8IF fake_IFS4.b.b7
#define _CCP9IF fake_IFS4.b.b8

#define _CCP1IE fake_IEC1.b.b0
#define _CCP2IE fake_IEC1.b.b1
#define _CCP3IE fake_IEC1.b.b2
#define _CCP4IE fake_IEC1.b.b3
#define _CCP5IE fake_IEC3.b.b4
#define _CCP6IE fake_IEC4.b.b5
#define _CCP7IE fake_IEC4.b.b6
#define _CCP8IE fake_IEC4.b.b7
#define _CCP9IE fake_IEC4.b.b8

#define _IPC6_CCP1IP_MASK      (7UL << 0)
#define _IPC6_CCP1IP_POSITION  (0u)
#define _IPC6_CCP2IP_MASK      (7UL << 4)
#define _IPC6_CCP2IP_POSITION  (4u)
#define _IPC7_CCP3IP_MASK      (7UL << 0)
#define _IPC7_CCP3IP_POSITION  (0u)
#define _IPC7_CCP4IP_MASK      (7UL << 4)
#define _IPC7_CCP4IP_POSITION  (4u)
#define _IPC15_CCP5IP_MASK     (7UL << 0)
#define _IPC15_CCP5IP_POSITION (0u)
#define _IPC16_CCP6IP_MASK     (7UL << 0)
#define _IPC16_CCP6IP_POSITION (0u)
#define _IPC16_CCP7IP_MASK     (7UL << 4)
#define _IPC16_CCP7IP_POSITION (4u)
#define _IPC16_CCP8IP_MASK     (7UL << 8)
#define _IPC16_CCP8IP_POSITION (8u)
#define _IPC16_CCP9IP_MASK     (7UL << 12)
#define _IPC16_CCP9IP_POSITION (12u)

#endif
