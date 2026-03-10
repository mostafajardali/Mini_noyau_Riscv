#include "platform.h"
#include "stdint.h"
#include "screen.h"
#include <string.h>
#include "trap.h"
#include <stdio.h>

#define NB_COL  (DISPLAY_WIDTH / 8)
#define IT_FREQ 20u
uint64_t static ticks=0;
void affiche_haut_droite(char*s){
    uint32_t l=(uint32_t)strlen(s);
    if (l>NB_COL) l=NB_COL;
    uint32_t debut=NB_COL-l;
    
    for (uint32_t i = 0; i < l; i++)
    {
        ecrit_car(0,debut+i,s[i]);
    }
}

void trap_handler(uint64_t mcause ,uint64_t mie, uint64_t mip){
    
   //x uint64_t is_it=mcause>>63;
    uint64_t cause= (mcause&0x7FFFFFFFFFFFFFFFULL);
    if ( cause==7)
    {
        uint64_t *c_t_cmp=(uint64_t*)CLINT_TIMER_CMP;
        uint64_t *c_t =(uint64_t*)  CLINT_TIMER;
        uint64_t delta = TIMER_FREQ / IT_FREQ;
        *c_t_cmp+=delta;
       // *c_t_cmp=(uint64_t)(*c_t+(TIMER_FREQ/IT_FREQ));
        ticks++;

        char buffer[16];
        uint64_t s=(uint64_t)(ticks/IT_FREQ)%60;
        uint64_t m = (ticks / IT_FREQ / 60) % 60;
        uint64_t h = (ticks / IT_FREQ / 3600);
        sprintf(buffer,"%02lu:%02lu:%02lu",h,m,s);
        affiche_haut_droite(buffer);
    }    
}
void init_traitant(void traitant(void)){
    __asm__("csrw mtvec,%0"::"r"(traitant));
}
void enable_timer(){
     uint64_t *c_t_cmp=(uint64_t*)CLINT_TIMER_CMP;
    uint64_t *c_t =(uint64_t*)  CLINT_TIMER;
    uint64_t delta = TIMER_FREQ / IT_FREQ;

    if (*c_t_cmp <= *c_t)
        *c_t_cmp = *c_t + delta;
    else
        *c_t_cmp += delta;    uint64_t x;
    __asm__("csrr %0,mie": "=r"(x));
    x|=1ULL<<7;
    __asm__("csrw mie,%0"::"r"(x));

    //  __asm__ volatile("csrr %0, mstatus" : "=r"(x));
    // x |= 1ULL << 3;
    // __asm__ volatile("csrw mstatus, %0" :: "r"(x));
}
uint32_t nbr_secondes(){
    return (uint32_t)(ticks / IT_FREQ);
}
