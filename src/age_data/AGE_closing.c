#include "AGE.h"
#include <stdio.h>

void closing(AgeDataNode *list) {
    while (list != NULL){
        destrfirst(list);
    }
}