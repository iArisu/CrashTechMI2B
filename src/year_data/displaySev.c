#include <stdio.h>
#include <stdlib.h>

#include "displaySev.h"

#define SIZE 20
#define SEVERITY 4

void displaySev(int tab[SEVERITY], int year){
    printf(" En %d, %d personnes sont victimes d'un accident.\n", year, tab[4]);
    printf("   ↣ %d en sortent indemnes.\n", tab[0]);
    printf("   ↣ %d sont tués par l'accident.\n", tab[1]);
    printf("   ↣ %d sont des bléssés grave.\n", tab[2]);
    printf("   ↣ %d sont légèrement bléssés.\n", tab[3]);
}

int main(){
    Display display;
    open_display(&display);
    uint32_t annee;
    ask_uint32(
        &display,
        &MODAL("Année","ok",0),
        "Pour quelle année souhaitez-vous regarder les statistiques ?", 
        "Année invalide",
        &annee
    );
    close_display(&display);
    return 0;
}