#include "platform.h"
#include "stdint.h"
#include "screen.h"
#include <string.h>
#include "trap.h"
#include <stdio.h>
#include "processus.h"


#include <cpu.h>
#define MAX_PROC 10
#define TAILLE_CHAINE 20
#define TAILLE_PILE 4096
#define NB_REGISTRES 18
typedef enum{
    ELU =0,
    ACTIVE =1,
    ENDORMI =2,
    MORT =3 
}etat;

struct processus
{
    int pid;
    char nom[TAILLE_CHAINE];
    etat etat_proc;
    uint64_t registre[NB_REGISTRES];
    int pile[TAILLE_PILE];
    uint64_t tmp_rev;
};

struct processus tab[MAX_PROC];
static int pid_suiv ;
struct processus *active;

void init_proc(){

   memset(tab, 0, sizeof(tab));
   tab[0].pid=0;
   strcpy(tab[0].nom,"idle");
   tab[0].etat_proc=ELU;
    memset(tab[0].registre, 0, sizeof(tab[0].registre));
    active=&tab[0];
   pid_suiv=1;

}
// int64_t cree_processus(void code(), char *nom){
//     if (pid_suiv>=MAX_PROC) return -1;
//     int pid=pid_suiv;
//     tab[pid].pid=pid;
//     strcpy(tab[pid].nom, nom);
//     tab[pid].etat_proc = ACTIVE;
//     memset(tab[pid].registre, 0, sizeof(tab[pid].registre));
//     tab[pid].registre[1] = (uint64_t)&tab[pid].pile[TAILLE_PILE];
//     tab[pid].registre[0]=(uint64_t)code;
//     pid_suiv+=1;
//     return pid;
// }

int64_t cree_processus(void code(), char *nom)
{
    int64_t indice = -1;

    for (int64_t i = 1; i < pid_suiv; i++) {
        if (tab[i].etat_proc == MORT) {
            indice = i;
            break;
        }
    }

    if (indice == -1) {
        if (pid_suiv >= MAX_PROC) {
            return -1;
        }
        indice = pid_suiv;
        pid_suiv++;
    }

    tab[indice].pid = indice;
    strcpy(tab[indice].nom, nom);
    tab[indice].etat_proc = ACTIVE;
    memset(tab[indice].registre, 0, sizeof(tab[indice].registre));

    tab[indice].registre[0] = (uint64_t)proc_launcher;

    tab[indice].registre[1] = (uint64_t)&tab[indice].pile[TAILLE_PILE];

    tab[indice].registre[18] = (uint64_t)code;

    return indice;
}
void ordonnance() {
    int ancien = active->pid;
    int nouv = -1;
    affiche_etats();
    for (int i = 0; i < pid_suiv; i++) {
        if (tab[i].etat_proc == ENDORMI && nbr_secondes() >= tab[i].tmp_rev) {
            tab[i].etat_proc = ACTIVE;
        }
    }

    for (int i = 1; i <= pid_suiv; i++) {
        int pid = (ancien + i) % pid_suiv;
        if (tab[pid].etat_proc == ACTIVE) {
            nouv = pid;
            break;
        }
    }

    if (nouv == -1) {
        nouv = 0;
    }

    if (ancien == nouv) {
        return;
    }

    if (tab[ancien].etat_proc == ELU) {
        tab[ancien].etat_proc = ACTIVE;
    }

    tab[nouv].etat_proc = ELU;
    active = &tab[nouv];

    ctx_sw(tab[ancien].registre, tab[nouv].registre);
}
int64_t mon_pid(){
    return active->pid;
}
char *mon_nom(){
    return active->nom;
}
// void idle()
// {
//     for (;;) {
//         printf("[%s] pid = %i\n", mon_nom(), mon_pid());
//         enable_it();
//         hlt();
//         disable_it();
//     }
// }

// void proc1() {
//     for (;;) {
//         printf("[%s] pid = %i\n", mon_nom(), mon_pid());
//         enable_it();
//         hlt();
//         disable_it();
//     }
// }
// void proc2() {
//     for (;;) {
//         printf("[%s] pid = %i\n", mon_nom(), mon_pid());
//         enable_it();
//         hlt();
//         disable_it();
//     }
// }
// void proc3() {
//     for (;;) {
//         printf("[%s] pid = %i\n", mon_nom(), mon_pid());
//         enable_it();
//         hlt();
//         disable_it();
//     }
// }
void dors(uint64_t nbr_secs){
    active->etat_proc=ENDORMI;
    active->tmp_rev=(uint64_t) nbr_secondes()+nbr_secs;
    ordonnance();
}
void idle()
{
    for (;;) {
        enable_it();
        hlt();
        disable_it();
    }
}

void proc1()
{
    for (int32_t i = 0; i < 2; i++) {
        printf("[temps = %u] processus %s pid = %i\n",
               nbr_secondes(),
               mon_nom(),
               mon_pid());
        dors(2);
    }
    fin_processus();
}

void proc2()
{
    for (;;) {
        printf("[temps = %u] processus %s pid = %i\n",
               nbr_secondes(),
               mon_nom(),
               mon_pid());
        dors(3);
    }
}

void proc3()
{
    for (;;) {
        printf("[temps = %u] processus %s pid = %i\n",
               nbr_secondes(),
               mon_nom(),
               mon_pid());
        dors(5);
    }
}
void fin_processus(){
    active->etat_proc=MORT;
    ordonnance();
}
void proc_launcher(void proc()){
    proc();
    fin_processus();
}

#define NB_COL  (DISPLAY_WIDTH / 8)


void affiche_etats(){
      for (int i = 0; i < pid_suiv; i++)
    {
        ecrit_car(0,i,tab[i].etat_proc);
    }
}
