#include "platform.h"
#include <stdint.h>
#include <string.h>
#include "font.h"
#include "ctype.h"

/* --- Constantes utiles (sans changer ta méthode) --- */
#define NB_COL  (DISPLAY_WIDTH / 8)
#define NB_LIG  (DISPLAY_HEIGHT / 8)

/* --- Curseur --- */
static uint32_t curseur_lig = 1;
static uint32_t curseur_col = 0;

/* Sauvegarde de la ligne de pixels sous l'ancien curseur (row 7) */
static uint32_t saved_underline[8];
static uint8_t underline_saved = 0;

uint64_t init_ecran(void){
    uint32_t val;
    uint32_t* adresse = 0;
    int found = 0;

    for (uint32_t i = 0; i < 32; i++)
    {
       adresse = (uint32_t*)(PCI_ECAM_BASE_ADDRESS + (i << 11));
       val = *adresse;
       uint16_t venderid = val & 0xFFFF;
       uint16_t deviceid = (val >> 16) & 0xFFFF;
       if (deviceid == 0x1111 && venderid == 0x1234)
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

    /* BAR4 et BAR6 comme dans ton code */
    adresse[4] = (uint32_t)BOCHS_DISPLAY_BASE_ADDRESS;
    adresse[6] = (uint32_t)BOCHS_CONFIG_BASE_ADDRESS;

    uint16_t *dispi = (uint16_t *)(BOCHS_CONFIG_BASE_ADDRESS + 0x500);

    /* Vérif ID : les 12 bits de poids fort doivent être 0xb0c */
    if ( (dispi[VBE_DISPI_INDEX_ID] & 0xFFF0u) != 0xB0C0u ) {
        return 2;
    }

    /* Disable avant config */
    dispi[VBE_DISPI_INDEX_ENABLE] = 0x0000u;

    dispi[VBE_DISPI_INDEX_XRES] = (uint16_t)DISPLAY_WIDTH;
    dispi[VBE_DISPI_INDEX_YRES] = (uint16_t)DISPLAY_HEIGHT;
    dispi[VBE_DISPI_INDEX_BPP]  = (uint16_t)DISPLAY_BPP;

    dispi[VBE_DISPI_INDEX_VIRT_WIDTH]  = (uint16_t)DISPLAY_WIDTH;
    dispi[VBE_DISPI_INDEX_VIRT_HEIGHT] = (uint16_t)DISPLAY_HEIGHT;

    dispi[VBE_DISPI_INDEX_BANK]     = 0x0000u;
    dispi[VBE_DISPI_INDEX_X_OFFSET] = 0x0000u;
    dispi[VBE_DISPI_INDEX_Y_OFFSET] = 0x0000u;

    /* Enable + LFB */
    dispi[VBE_DISPI_INDEX_ENABLE] = 0x0041u;

    return 0;
}

/* Framebuffer */
static uint32_t (*const display_base)[DISPLAY_HEIGHT][DISPLAY_WIDTH] =
    (uint32_t (* const)[DISPLAY_HEIGHT][DISPLAY_WIDTH]) BOCHS_DISPLAY_BASE_ADDRESS;

void pixel(uint32_t x, uint32_t y, uint32_t couleur){
    if (x >= DISPLAY_WIDTH || y >= DISPLAY_HEIGHT) return;
    (*display_base)[y][x] = couleur;
}

void ecrit_car(uint32_t lig, uint32_t col, char c)
{
    uint32_t x_base = col * 8;
    uint32_t y_base = lig * 8;

    for (uint32_t row = 0; row < 8; row++)
    {
        /* Cast sûr même si font.h déclare char */
        uint8_t line = (uint8_t)font8x8_basic[(uint8_t)c][row];

        for (uint32_t i = 0; i < 8; i++)
        {
            if (line & (1u << i))
                pixel(x_base + i, y_base + row, 0x00FFFFFF);
            else
                pixel(x_base + i, y_base + row, 0x00000000);
        }
    }
}

void efface_ecran(void)
{
    for (uint32_t y = 0; y < DISPLAY_HEIGHT; y++) {
        for (uint32_t x = 0; x < DISPLAY_WIDTH; x++) {
            (*display_base)[y][x] = 0x00000000;
        }
    }
    curseur_lig = 1;
    curseur_col = 0;
    underline_saved = 0;
}

/* ✅ Fix minimal : restaurer la ligne de pixels sous le curseur */
void place_curseur(uint32_t lig, uint32_t col)
{
    /* 1) Restaurer l'ancien underline (au lieu de mettre noir) */
    if (underline_saved) {
        uint32_t x0_old = curseur_col * 8;
        uint32_t y_old  = curseur_lig * 8 + 7;
        for (uint32_t i = 0; i < 8; i++) {
            pixel(x0_old + i, y_old, saved_underline[i]);
        }
    }

    /* 2) Mettre à jour la position */
    curseur_lig = lig;
    curseur_col = col;

    /* 3) Sauvegarder la ligne sous le nouveau curseur */
    uint32_t x0 = curseur_col * 8;
    uint32_t y  = curseur_lig * 8 + 7;
    for (uint32_t i = 0; i < 8; i++) {
        saved_underline[i] = (*display_base)[y][x0 + i];
    }
    underline_saved = 1;

    /* 4) Dessiner le curseur */
    for (uint32_t i = 0; i < 8; i++) {
        pixel(x0 + i, y, 0x00FFFFFF);
    }
}

void defilement(void)
{
    uint32_t *base = (uint32_t *)BOCHS_DISPLAY_BASE_ADDRESS;

    /* On laisse la ligne 0 intacte (réservée horloge),
       et on remonte de 1 ligne de texte = 8 pixels */
    memmove(
        base + 8  * DISPLAY_WIDTH,      /* dest: début ligne 1 */
        base + 16 * DISPLAY_WIDTH,      /* src : début ligne 2 */
        (DISPLAY_HEIGHT - 16) * DISPLAY_WIDTH * sizeof(uint32_t)
    );

    /* Effacer les 8 dernières lignes pixel */
    for (uint32_t y = DISPLAY_HEIGHT - 8; y < DISPLAY_HEIGHT; y++) {
        for (uint32_t x = 0; x < DISPLAY_WIDTH; x++) {
            base[y * DISPLAY_WIDTH + x] = 0x00000000;
        }
    }

    underline_saved = 0; /* l'image a bougé */
}

void traite_car(char c){
    unsigned char uc = (unsigned char)c;
    if (uc > 127) return;

    /* caractères imprimables 32..126 */
    if (uc >= 32 && uc <= 126)
    {
        ecrit_car(curseur_lig, curseur_col, (char)uc);

        if (curseur_col == (NB_COL - 1)) {
            curseur_col = 0;
            curseur_lig++;
        } else {
            curseur_col++;
        }

        if (curseur_lig >= NB_LIG) {
            defilement();
            curseur_lig = NB_LIG - 1;
        }

        place_curseur(curseur_lig, curseur_col);
        return;
    }

    switch (uc)
    {
        case 8: /* BS */
            if (curseur_col > 0) {
                curseur_col--;
                place_curseur(curseur_lig, curseur_col);
            }
            break;

        case 9: /* HT */
        {
            uint32_t next_tab = (curseur_col + 8) & ~7u;
            if (next_tab >= NB_COL) {
                curseur_lig++;
                curseur_col = 0;
            } else {
                curseur_col = next_tab;
            }

            if (curseur_lig >= NB_LIG) {
                defilement();
                curseur_lig = NB_LIG - 1;
            }
            place_curseur(curseur_lig, curseur_col);
            break;
        }

        case 10: /* LF */
            curseur_col = 0;
            curseur_lig++;
            if (curseur_lig >= NB_LIG) {
                defilement();
                curseur_lig = NB_LIG - 1;
            }
            place_curseur(curseur_lig, curseur_col);
            break;

        case 12: /* FF */
            efface_ecran();
            place_curseur(1, 0);
            break;

        case 13: /* CR */
            curseur_col = 0;
            place_curseur(curseur_lig, curseur_col);
            break;

        default:
            break;
    }
}