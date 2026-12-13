#include "MAIN_COMM_Var.h"
#include "utils.h"

__IO t_MAIN_COMM_Var MAIN_COMM_Var;

void MAIN_COMM_Var_Init(void)
{
  struct_to_zero((u8*)&MAIN_COMM_Var, sizeof(t_MAIN_COMM_Var));
}

void MAIN_COMM_Var_ResetStatus(void)
{
  struct_to_zero((u8*)&MAIN_COMM_Var.status, sizeof(t_MAIN_COMM_Status));
}
