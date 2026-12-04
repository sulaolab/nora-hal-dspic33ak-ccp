// SPDX-FileCopyrightText: 2026 SulaoLab
// SPDX-License-Identifier: MIT-0

#include <assert.h>

#include "nora_ccp.h"

int main(void)
{
    assert(NORA_CCP1 == 0);
    assert(NORA_CCP9 == 8);
    assert(NORA_CCP_INST_COUNT == 9);
    assert(NORA_CCP_OK == 0);
    assert(NORA_CCP_CLK_PERIPHERAL == 0x0);
    assert(NORA_CCP_CLK_CLKGEN13 == 0x1);
    assert(NORA_CCP_CLK_EXT_TCKI == 0x7);
    assert(NORA_CCP_PS_1 == 0x0);
    assert(NORA_CCP_PS_64 == 0x3);
    return 0;
}
