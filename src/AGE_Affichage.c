#include <stdio.h>
#include <stdlib.h>
#include "load.h"
#include "AGE.h"

void AgeAffichage(){
  printf("quel age de victime souhaitez vous consulter ?\n");
  int age=0;
  scanf("%d",&age);
  printf("quel sont les filtres que vous souhaitez ?\n categorie genre:\n    Aucun (0)\n     Homme (1)\n    Femme (2)\n    Autre (3)\n");
  int filtrea=0;
  scanf("%d",&filtrea);
  printf("quel sont les filtres que vous souhaitez ?\n categorie user_type :\n    Aucun (0)\n     Conducteurs (1)\n    Passager (2)\n    Pieton (3)\n");
  int filtreb=0;
  scanf("%d",&filtreb);
  
}
