#include "platform.h"
#include "stdint.h"
#include "screen.h"
#include <string.h>
#include "trap.h"
#include <stdio.h>

#define MAX_PROC 10
#define TAILLE_CHAINE 20
#define TAILLE_PILE 4096
#define NB_REGISTRES 18
typedef enum{
    ELU =0,
    ACTIVE =1
}etat;

struct processus
{
    int pid;
    char nom[TAILLE_CHAINE];
    etat etat_proc;
    uint64_t registre[NB_REGISTRES];
    int pile[TAILLE_PILE];
};

struct processus tab[MAX_PROC];
static int pid_suiv ;
static int pid_courant ;
struct processus *active;

void init_proc(){

   memset(tab, 0, sizeof(tab));
   tab[0].pid=0;
   strcpy(tab[0].nom,"idle");
   tab[0].etat_proc=ELU;
    memset(tab[0].registre, 0, sizeof(tab[0].registre));
    active=&tab[0];
   //pid_courant=0;
   pid_suiv=1;

}
int64_t cree_processus(void code(), char *nom){
    if (pid_suiv>=MAX_PROC) return -1;
    int pid=pid_suiv;
    tab[pid].pid=pid;
    strcpy(tab[pid].nom, nom);
    tab[pid].etat_proc = ACTIVE;
    memset(tab[pid].registre, 0, sizeof(tab[pid].registre));
    tab[pid].registre[1] = (uint64_t)&tab[pid].pile[TAILLE_PILE];
    tab[pid].registre[0]=(uint64_t)code;
    pid_suiv+=1;
    return pid;
}
void ordonnance() {
    int ancien = active->pid;
    int suivant = (ancien + 1) % pid_suiv;

    tab[ancien].etat_proc = ACTIVE;
    tab[suivant].etat_proc = ELU;
    active = &tab[suivant];

    ctx_sw(tab[ancien].registre, tab[suivant].registre);
}
int64_t mon_pid(){
    return active->pid;
}
char *mon_nom(){
    return active->nom;
}
void idle()
{
    for (int i = 0; i < 3; i++) {
        printf("[idle] je tente de passer la main a proc1...\n");
        ctx_sw(tab[0].registre, tab[1].registre);
        printf("[idle] proc1 m'a redonne la main\n");
    }
    printf("[idle] je bloque le systeme\n");
    hlt();
}

void proc1()
{
    for (;;) {
        printf("[proc1] idle m'a donne la main\n");
        printf("[proc1] je tente de lui la redonner...\n");
        ctx_sw(tab[1].registre, tab[0].registre);
    }
}