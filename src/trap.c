#include "platform.h"
#include "stdint.h"
#include "screen.h"


#define NB_COL  (DISPLAY_WIDTH / 8)

void affiche_haut_droite(char*s){
    uint32_t l=(uint32_t)strlen(s);
    uint32_t debut=NB_COL-l;
    if (l>NB_COL) l=NB_COL;
    for (uint32_t i = 0; i < l; i++)
    {
        ecrit_car(0,debut+i,s[i]);
    }
}

void trap_handler(uint64_t mcause ,uint64_t mie, uint64_t mip){
    uint64_t mie1=mie|1<<7;
    uint64_t is_it=mcause>>63;
    uint64_t cause= (mcause&0x7fffffff);
    if (is_it && cause==7)
    {
        /* code */
    }
    
}