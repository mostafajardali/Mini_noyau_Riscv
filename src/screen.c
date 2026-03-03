#include "platform.h"
#include <stdint.h>
#include <string.h>
#include "font.h"


static uint32_t (*const display_base)[DISPLAY_HEIGHT][DISPLAY_WIDTH] =
    (uint32_t (*const)[DISPLAY_HEIGHT][DISPLAY_WIDTH]) BOCHS_DISPLAY_BASE_ADDRESS;


static uint32_t curseur_lig = 1; 
static uint32_t curseur_col = 0;

uint64_t init_ecran(void)
{
    uint32_t val;
    uint32_t *adresse = 0;
    int found = 0;

    for (uint32_t i = 0; i < 32; i++)
    {
        adresse = (uint32_t *)(PCI_ECAM_BASE_ADDRESS + (i << 11));
        val = *adresse;

        uint16_t venderid = val & 0xFFFFu;
        uint16_t deviceid = (val >> 16) & 0xFFFFu;

        if (deviceid == 0x1111u && venderid == 0x1234u)
        {
            found = 1;
            break;
        }
    }

    if (!found)
        return 1; 

    uint32_t status_command = adresse[1];
    uint32_t status = status_command & 0xFFFF0000u;
    uint32_t command = status_command & 0x0000FFFFu;

    command |= 0x0007u;
    adresse[1] = status | command;

    adresse[4] = (uint32_t)BOCHS_DISPLAY_BASE_ADDRESS;
    adresse[6] = (uint32_t)BOCHS_CONFIG_BASE_ADDRESS;

    volatile uint16_t *dispi = (volatile uint16_t *)(BOCHS_CONFIG_BASE_ADDRESS + 0x500);

    if ((dispi[0] >> 4) != 0x0b0c)
        return 2;

    dispi[4] = 0x0000u;

    dispi[1] = (uint16_t)DISPLAY_WIDTH;
    dispi[2] = (uint16_t)DISPLAY_HEIGHT;
    dispi[3] = (uint16_t)DISPLAY_BPP;

    dispi[6] = (uint16_t)DISPLAY_WIDTH;
    dispi[7] = (uint16_t)DISPLAY_HEIGHT;

    /* bank / offsets */
    dispi[5] = 0x0000u;
    dispi[8] = 0x0000u;
    dispi[9] = 0x0000u;

    /* enable + LFB */
    dispi[4] = 0x0041u;

    return 0;
}

void pixel(uint32_t x, uint32_t y, uint32_t couleur)
{
    if (x >= DISPLAY_WIDTH || y >= DISPLAY_HEIGHT)
        return;
    (*display_base)[y][x] = couleur;
}

void ecrit_car(uint32_t lig, uint32_t col, char c)
{
    uint32_t x_base = col * 8u;
    uint32_t y_base = lig * 8u;

    for (uint32_t row = 0; row < 8u; row++)
    {
        uint8_t line = font8x8_basic[(uint8_t)c][row];

        for (uint32_t i = 0; i < 8u; i++)
        {
            /* bit 7 = pixel gauche (sinon miroir) */
            if (line & (1u << (7u - i)))
                pixel(x_base + i, y_base + row, 0x00FFFFFFu);
            else
                pixel(x_base + i, y_base + row, 0x00000000u);
        }
    }
}

void efface_ecran(void)
{
    for (uint32_t y = 0; y < DISPLAY_HEIGHT; y++)
    {
        for (uint32_t x = 0; x < DISPLAY_WIDTH; x++)
        {
            (*display_base)[y][x] = 0x00000000u;
        }
    }

    curseur_lig = 1;
    curseur_col = 0;
}

void place_curseur(uint32_t lig, uint32_t col)
{
    uint32_t nb_col = DISPLAY_WIDTH / 8u;
    uint32_t nb_lig = DISPLAY_HEIGHT / 8u;

    if (curseur_lig < nb_lig && curseur_col < nb_col)
    {
        uint32_t x0 = curseur_col * 8u;
        uint32_t y = curseur_lig * 8u + 7u;
        for (uint32_t i = 0; i < 8u; i++)
            (*display_base)[y][x0 + i] ^= 0x00FFFFFFu;
    }

    curseur_lig = lig;
    curseur_col = col;

    /* mettre nouveau curseur (XOR) */
    if (curseur_lig < nb_lig && curseur_col < nb_col)
    {
        uint32_t x0 = curseur_col * 8u;
        uint32_t y = curseur_lig * 8u + 7u;
        for (uint32_t i = 0; i < 8u; i++)
            (*display_base)[y][x0 + i] ^= 0x00FFFFFFu;
    }
}

void defilement(void)
{
    uint32_t W = DISPLAY_WIDTH;
    uint32_t H = DISPLAY_HEIGHT;

    uint32_t *base = (uint32_t *)BOCHS_DISPLAY_BASE_ADDRESS;

    /* on garde la bande du haut (0..7) intacte, scroll à partir de y=8 */
    memmove(base + 8u * W, base + 16u * W, (H - 16u) * W * sizeof(uint32_t));

    /* effacer les 8 dernières lignes */
    for (uint32_t y = H - 8u; y < H; y++)
    {
        for (uint32_t x = 0; x < W; x++)
        {
            base[y * W + x] = 0x00000000u;
        }
    }
}

void traite_car(char c)
{
    unsigned char uc = (unsigned char)c;

    uint32_t NB_COL = DISPLAY_WIDTH / 8u;
    uint32_t NB_LIG = DISPLAY_HEIGHT / 8u;

    /* imprimables */
    if (uc >= 32u && uc <= 126u)
    {
        ecrit_car(curseur_lig, curseur_col, (char)uc);

        curseur_col++;
        if (curseur_col >= NB_COL)
        {
            curseur_col = 0;
            curseur_lig++;
        }

        if (curseur_lig >= NB_LIG)
        {
            defilement();
            curseur_lig = NB_LIG - 1u;
        }

        place_curseur(curseur_lig, curseur_col);
        return;
    }

    switch (uc)
    {
    case 8: /* BS */
        if (curseur_col > 0)
        {
            curseur_col--;
        }
        else if (curseur_lig > 1)
        {
            curseur_lig--;
            curseur_col = NB_COL - 1u;
        }
        ecrit_car(curseur_lig, curseur_col, ' ');
        place_curseur(curseur_lig, curseur_col);
        break;

    case 9: /* TAB */
    {
        uint32_t next_tab = (curseur_col + 8u) & ~7u;
        if (next_tab >= NB_COL)
        {
            curseur_col = 0;
            curseur_lig++;
        }
        else
        {
            curseur_col = next_tab;
        }

        if (curseur_lig >= NB_LIG)
        {
            defilement();
            curseur_lig = NB_LIG - 1u;
        }
        place_curseur(curseur_lig, curseur_col);
        break;
    }

    case 10: 
        curseur_lig++;
        if (curseur_lig >= NB_LIG)
        {
            defilement();
            curseur_lig = NB_LIG - 1u;
        }
        place_curseur(curseur_lig, curseur_col);
        break;

    case 12:
        efface_ecran();
        place_curseur(curseur_lig, curseur_col);
        break;

    case 13: 
        curseur_col = 0;
        place_curseur(curseur_lig, curseur_col);
        break;

    default:
        break;
    }
}