#ifndef PROCESSUS_H
#define PROCESSUS_H



#include "stdint.h"



/* fonctions de gestion des processus */
void init_proc(void);
int64_t cree_processus(void code(), char *nom);
void ordonnance(void);
int64_t mon_pid(void);
char *mon_nom(void);
void idle(void);
void proc1(void);
void proc2(void);
void proc3(void);
void dors(uint64_t nbr_secs);
void fin_processus(void);
void proc_launcher(void proc());
void ctx_sw(uint64_t *ancien, uint64_t *nouveau);
#endif