#include <stdio.h>
#include <stdlib.h>

#include "ACC.h"
#include "load.h"

#define SIZE 20
#define SEVERITY 4

void nbCrash(Accident tab[SIZE], int year){
    Accident* cur = tab[year];
    if (cur==NULL){
        printf("Il n'y a pas eu d'accidents routiers en %d.\n", &year);
    }
    int crash = 1;
    while(cur->next!=NULL){
        if(cur->next->accident.collision_id != cur->accident.collision_id){
            crash++;
        }
    }
    printf("En %d, il y a eu %d accidents.\n", &year, &crash);
}

int* nbSeverity(Accident* tab[SIZE], int year){
    int sev[SEVERITY+1]={0};
    if (sev == NULL){
        exit(1);
    }
    Accident* cur = tab[year];
    if(cur==NULL){
        exit(2);
    }
    else {
        while (cur!=NULL){
            if(cur->accident.severity==1){
                tab[0]++; //indemne
            }
            else if(cur->accident.severity==2){
                tab[1]++; //tues
            }
            else if(cur->accident.severity==3){
                tab[2]++; //grave
            }
            else if(cur->accident.severity==4){
                tab[3]++; //leger
            }
            tab[4]++;     //nb total victims
            cur=cur->next;
        }
    }
    return sev;
}