#include <stdio.h>
#include <stdlib.h>

#include "insertAcc.h"

Accident* insertAccident(Accident* tab, CarCrashCSVRow row){
    Accident* new = malloc(sizeof(Accident));
    new->accident = row;
    new->next = NULL;
    if (tab==NULL){
        return new;
    }
    else if((tab->accident.collision_id)<(new->accident.collision_id)){
        Accident* tmp = tab;
        tab = new;
        new->next = tmp;
        return tab;
    }
    else {
        tab->next = insertAccident(tab->next, new);
    }
}

Accident* createTab(FILE* f){
    if (file==NULL){
        exit(44);
    }
    Accident tab[SIZE] = malloc(SIZE*sizeof(Accident));
    if(tab==NULL){
        exit(47);
    }
    for(int i = 0; i<SIZE; i++){
        tab[i]=NULL;
    }
    CarCrashCSVRow row = malloc(sizeof(CarCrashCSVRow));
    while (read_crash_row(file, &row)) {
      int index = (row.year)-2005;
      tab[index] = insertAccident(tab[index], row);
    }
    return tab;
}