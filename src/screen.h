#ifndef __SCREEN_H__
#define __SCREEN_H__

#include <stdint.h>

uint64_t init_ecran(void);

void pixel(uint32_t x, uint32_t y, uint32_t couleur);

void ecrit_car(uint32_t lig, uint32_t col, char c);

void efface_ecran(void);
void place_curseur(uint32_t lig, uint32_t col);
void defilement(void);

void traite_car(char c);

#endif