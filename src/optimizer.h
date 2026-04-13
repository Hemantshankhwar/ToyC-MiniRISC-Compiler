#ifndef OPTIMIZER_H
#define OPTIMIZER_H

#include "tac.h"

/* Optimize a TAC list in-place. Returns the (possibly new) head. */
TACInstr *optimize_tac(TACInstr *head);

#endif
