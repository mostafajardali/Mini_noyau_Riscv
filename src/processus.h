#ifndef PROCESSUS_H
#define PROCESSUS_H



#include "stdint.h"




void init_proc();
void ctx_sw(uint64_t* ancien,uint64_t *nouveau);

#endif