#ifndef PROCESSUS_H
#define PROCESSUS_H



#include "stdint.h"



/* fonctions de gestion des processus */
void init_proc(void);
int64_t cree_processus(void (*code)(), char *nom);
void ordonnance(void);

/* informations sur le processus courant */
int64_t mon_pid(void);
char *mon_nom(void);

void ctx_sw(uint64_t* ancien,uint64_t *nouveau);
void idle(); 
void proc1() ;
void proc2() ;
void proc3() ;

#endif