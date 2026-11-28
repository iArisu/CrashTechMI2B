#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
/*
#include "year_data_crash.h"
#include "stYear.h"
#include "insertAcc.h"
#include "displaySev.h"


int main_yeardata(FILE* file){
    YearDataCrash tab[20] = createTab(file);
    fclose(file);
    int stop=0;
    while (stop!=1){
        int back =0;
        Display display;
        display_open(&display);
        uint32_t annee;
        ask_uint32(
            &display,
            &MODAL("Année","ok",0),
            "Pour quelle année souhaitez-vous regarder les statistiques ?", 
            "Année invalide",
            &annee
        );
        display_close(&display);
        while (back!=1){
            ...                                                //demande de quelle stat
            ...                                                //recup de stat
            if(... == 1){
                int nb = nbCrash(tab, annee);
            }
            else if (... == 2){
                int SEV[SEVERITY] = nbSeverity(tab, annee);
                displaySev(SEV, annee);
            }
            printf("  0 : Continue          1 : Retour\n");
            scanf("%d", &back);
        }
        printf("  0 : Continue          1 : Quitter\n");
        scanf("%d", &stop);
    }
    return EXIT_SUCCESS;
}*/