#ifndef TRAP_H
#define TRAP_H

#include <stdint.h>

extern void mon_traitant(void);

void trap_handler(uint64_t mcause, uint64_t mie, uint64_t mip);
void init_traitant(void (*traitant)(void));
void enable_timer(void);
uint32_t nbr_secondes(void);
void affiche_haut_droite(char *s);

#endif