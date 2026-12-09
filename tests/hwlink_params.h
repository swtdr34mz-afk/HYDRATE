/* DURST's parameters as tests/hwlink_test.cpp asks for them: a whole number or a choice goes by its steps */
#pragma once
#include "Params.h"
inline int nparams() { return hy::NPARAM; }
inline bool isChoice(int p) { return hw::stepped(p); }
inline bool isSwitch(int) { return false; }
inline int choices(int p) { return hw::steps(p); }
