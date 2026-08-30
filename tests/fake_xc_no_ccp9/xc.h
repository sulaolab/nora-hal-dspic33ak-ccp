// SPDX-FileCopyrightText: 2026 SulaoLab
// SPDX-License-Identifier: MIT-0

#ifndef TEST_FAKE_XC_NO_CCP9_H
#define TEST_FAKE_XC_NO_CCP9_H

/*
 * A device header for a part without the complete CCP1..CCP9 inventory.
 *
 * The backend decides that from the DFP's own capability macros rather than a
 * compiler part-name test, so removing the CCP9CON1 macro is exactly what a
 * smaller part looks like to it. Put this directory ahead of fake_xc on the
 * include path to build the unsupported-device path.
 */

#include "../fake_xc/xc.h"

#undef CCP9CON1

#endif
