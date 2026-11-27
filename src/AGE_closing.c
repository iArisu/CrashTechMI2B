#include "AGE.h"
#include <stdio.h>

void closing(chainon* chain){
        while (chain != NULL){
            destrfirst(chain);
        }
}