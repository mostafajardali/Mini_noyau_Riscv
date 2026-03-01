#include "platform.h"
#include <stdint.h>
#include <string.h>

uint64_t init_ecran(void){
    uint32_t val;
    uint32_t* adresse;
    int found = 0;
    for (uint32_t i = 0; i < 32; i++)
    {
       adresse=(uint32_t*)(PCI_ECAM_BASE_ADDRESS +(i<< 11));
       val=*adresse;
       uint16_t venderid=val & 0xFFFF;
       uint16_t deviceid=(val>>16)&0xFFFF;
       if (deviceid==0x1111 && venderid==0x1234)
       {
        found = 1;
        break;
       }
    }
     if (!found) {
        return 1; /* écran non trouvé */
    }

    uint32_t status_command = adresse[1];
    uint32_t status = status_command & 0xFFFF0000u;
    uint32_t command = status_command & 0x0000FFFFu;

    command |= 0x0007u; 

    adresse[1] = status | command;
    adresse[4] = (uint32_t)BOCHS_DISPLAY_BASE_ADDRESS;
    adresse[6] = (uint32_t)BOCHS_CONFIG_BASE_ADDRESS; 
    uint16_t *dispi = (uint16_t *)(BOCHS_CONFIG_BASE_ADDRESS + 0x500);
    if ((dispi[0]>>4)!=0x0b0c)
    {
       return 2;
    }
    dispi[4]=0x0000u;
    dispi[1] = (uint16_t)DISPLAY_WIDTH;    
    dispi[2] = (uint16_t)DISPLAY_HEIGHT;   
    dispi[3] = (uint16_t)DISPLAY_BPP;      

    dispi[6] = (uint16_t)DISPLAY_WIDTH;    
    dispi[7] = (uint16_t)DISPLAY_HEIGHT;   

    dispi[5] = 0x0000u;                    
    dispi[8] = 0x0000u;                    
    dispi[9] = 0x0000u;                    

    dispi[4] = 0x0041u;

    return 0;
    
}
static uint32_t (*const display_base)[DISPLAY_HEIGHT][DISPLAY_WIDTH] = (uint32_t (* const)[DISPLAY_HEIGHT][DISPLAY_WIDTH]) BOCHS_DISPLAY_BASE_ADDRESS;  
void pixel(uint32_t x, uint32_t y, uint32_t couleur){
    if (x >= DISPLAY_WIDTH || y >= DISPLAY_HEIGHT) return;
    (*display_base)[y][x]=couleur;
}
    
void ecrit_car(uint32_t lig, uint32_t col, char c){
    
}

void efface_ecran(void){}

void place_curseur(uint32_t lig, uint32_t col){}

void defilement(void){}

void traite_car(char c){}