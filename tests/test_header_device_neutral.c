// SPDX-FileCopyrightText: 2026 SulaoLab
// SPDX-License-Identifier: MIT-0

/*
 * The public contract is device-neutral: it compiles with no part macro defined
 * and pulls in no device header. Capability gating belongs to the backend.
 */

#include "nora_ccp_input_capture.h"

int main(void)
{
    return NORA_CCP_INST_COUNT == 9 ? 0 : 1;
}
