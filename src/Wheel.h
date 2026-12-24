/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DURST) */
/* The mouse wheel on a list of names (waves, filter types, modes, mod sources ...): it goes through the list as the menu
   shows it, wheel down = the next one below. Numbers, times and on / off: wheel up = more. */
#pragma once
#include "Params.h"

namespace wheel {
inline bool names(int p)
{
    using namespace hy;
    if (p < 0 || p >= NPARAM)
        return false;
    if (p == pFx(0, FX_PRESET) || p == pFx(1, FX_PRESET))
        return true;
    const ParamDef &d = pdef(p);
    if (d.kind == K_WAVE || d.kind == K_SRC || d.kind == K_DST)
        return true;
    if (d.kind != K_CHOICE)
        return false;
    for (int i = (int)d.lo; i <= (int)d.hi; i++) {       /* (a choice of numbers - octaves, divisions - counts as a value) */
        const char c = d.choice[i][0];
        if ((c >= '0' && c <= '9') || c == '+' || c == '-')
            return false;
    }
    return true;
}
} // namespace wheel
