// SPDX-FileCopyrightText: 2026 SulaoLab
// SPDX-License-Identifier: MIT-0

#ifndef TEST_FAKE_XC_H
#define TEST_FAKE_XC_H

#include <stdint.h>

#define DECLARE_CCP(n)                     \
    extern volatile uint32_t CCP##n##CON1; \
    extern volatile uint32_t CCP##n##CON2; \
    extern volatile uint32_t CCP##n##STAT; \
    extern volatile uint32_t CCP##n##PR;   \
    extern volatile uint32_t CCP##n##BUF

DECLARE_CCP(1);
DECLARE_CCP(2);
DECLARE_CCP(3);
DECLARE_CCP(4);
DECLARE_CCP(5);
DECLARE_CCP(6);
DECLARE_CCP(7);
DECLARE_CCP(8);
DECLARE_CCP(9);

extern volatile uint32_t IFS1;
extern volatile uint32_t IFS3;
extern volatile uint32_t IFS4;
extern volatile uint32_t IEC1;
extern volatile uint32_t IEC3;
extern volatile uint32_t IEC4;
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
