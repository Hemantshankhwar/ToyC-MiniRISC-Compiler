#ifndef CODEGEN_H
#define CODEGEN_H

#include "tac.h"

/* Generate MiniRISC assembly from optimized TAC.
   Writes to fp. */
void generate_assembly(TACInstr *head, FILE *fp);

#endif
