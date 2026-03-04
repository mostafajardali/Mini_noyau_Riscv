    #include "platform.h"
    #include <stdint.h>
    #include <string.h>
    #include "font.h"
    #include "ctype.h"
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
        

    void ecrit_car(uint32_t lig, uint32_t col, char c)
    {
        uint32_t x_base = col * 8;
        uint32_t y_base = lig * 8;

        for (uint32_t row = 0; row < 8; row++)
        {
            uint8_t line = font8x8_basic[(uint8_t)c][row];

            for (uint32_t i = 0; i < 8; i++)
            {
                if (line & (1 << i))
                {
                    pixel(x_base + i, y_base + row, 0x00FFFFFF);
                }
                else
                {
                    pixel(x_base + i, y_base + row, 0x0);
                }
            }
        }
    }
        
    static uint32_t curseur_lig = 0;
    static uint32_t curseur_col = 0;

    void efface_ecran(void)
    {
        for (uint32_t y = 0; y < DISPLAY_HEIGHT; y++) {
            for (uint32_t x = 0; x < DISPLAY_WIDTH; x++) {
                (*display_base)[y][x] = 0x00000000; 
            }
        }
        curseur_lig = 1;
        curseur_col = 0;
    }

    void place_curseur(uint32_t lig, uint32_t col)
    {
        uint32_t x0 = curseur_col * 8;
        uint32_t y  = curseur_lig * 8 + 7;   

        for (uint32_t i = 0; i < 8; i++) {
            pixel(x0 + i, y, 0x00000000); 
        }
        curseur_lig = lig;
        curseur_col = col;

        x0 = curseur_col * 8;
        y  = curseur_lig * 8 + 7;

        for (uint32_t i = 0; i < 8; i++) {
            pixel(x0 + i, y, 0x00FFFFFF); 
        }
    }   

    void defilement(void)
    {
        uint32_t *base = (uint32_t *)BOCHS_DISPLAY_BASE_ADDRESS;

    
        memmove(
            base + 8  * DISPLAY_WIDTH,                         
            base + 16 * DISPLAY_WIDTH,                         
            (DISPLAY_HEIGHT - 16) * DISPLAY_WIDTH * sizeof(uint32_t)
        );

        for (uint32_t y = DISPLAY_HEIGHT - 8; y < DISPLAY_HEIGHT; y++) {
            for (uint32_t x = 0; x < DISPLAY_WIDTH; x++) {
                base[y * DISPLAY_WIDTH + x] = 0x00000000;      
            }
        }
    }
    void traite_car(char c){
        unsigned char uc = (unsigned char)c;
        if (uc > 127) return;
        if (uc<127 && uc>31)
        {
            ecrit_car(curseur_lig,curseur_col,(char)uc);
            
            
            if (curseur_col==127){
                curseur_col=0;
                curseur_lig++;
                if (curseur_lig >= 96) {
                    defilement();
                    curseur_lig = 95;
                }
            
            }else{
                curseur_col++;
            }
            place_curseur(curseur_lig,curseur_col);
            return;
        }
        switch (uc)
            {
            case 8 :
                if (curseur_col>0)
                {
                    curseur_col--;
                    ecrit_car(curseur_lig, curseur_col, ' ');
                    place_curseur(curseur_lig, curseur_col);
                }
                
                break;
            case 9:
                {
                    uint32_t next_tab = (curseur_col + 8) & ~7u;

                    while (curseur_col < next_tab) {
                        ecrit_car(curseur_lig, curseur_col, ' ');
                        curseur_col++;
                    }

                    place_curseur(curseur_lig, curseur_col);
                }
                break;
            case 10 :
                curseur_col=0;
                curseur_lig++;
                if (curseur_lig >= 96) {
                    defilement();
                    curseur_lig = 95;
                }
                place_curseur(curseur_lig, curseur_col);
                break;
            case 12 :
                efface_ecran();
                place_curseur(1, 0);
                break;
            case 13 :
                curseur_col=0;  
                place_curseur(curseur_lig, curseur_col);
                break;
            default:
                break;
            }
        }
        
