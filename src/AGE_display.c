#include "AGE.h"
#include <stdio.h>

void AgeDisplay(chainon*chain){
    printf("voulez vous ajouter des filtres ? o (oui) / n (non) \n");
    char answerf;
    char answerg='t';
    char answerp='t';
    scanf("%c", &answerf);

    if (answerf=='o'){
        printf("filtre 1. genre. quel est le genre des victimes que vous shouaitez consulter ? h (homme) / f (femme) / a (autre) / t (tous) \n");
        scanf("%c", &answerg);
        printf("filtre 2. emplacement. quel est la place des victimes que vous shouaitez consultez ? c (conducteur) / p (passagé) / i (pieton) / t (tout) \n");
        scanf("%c", &answerp);
    }

    else {
        printf("vous avez choisis de ne pas metre de filtres\n");
    }

    printf("quel age de victimes shouaitez vous consulter ?");
    int age;
    scanf("%d", &age);
    printf("vous avez choisi de lire les informations pour les personnes ayant %d ans.", age);

    chainon* itterateur = chain;

    while (itterateur != NULL && age != itterateur->age){
        itterateur=itterateur->next;
    }

    int emplacement=0;

    switch (answerp) {
        case 't' :
        emplacement = 0;
        case 'c' :
        emplacement = 1;
        case 'p' :
        emplacement = 2;
        case 'i' :
        emplacement = 3;
    }

    int population=0;

    switch (answerg) {
        case 't' :
        population=itterateur->Male[emplacement]+itterateur->Female[emplacement]+itterateur->Others[emplacement];
        case 'h' :
        population=itterateur->Male[emplacement];
        case 'f' :
        population=itterateur->Female[emplacement];
        case 'a' :
        population=itterateur->Others[emplacement];
    }

    int total = itterateur->Male[0]+itterateur->Female[0]+itterateur->Others[0];

    float pourcentage = ((float)population)/((float)total);

    printf("il y a %f des victimes ", pourcentage);

    switch (answerg) {
        case 't' :
        printf("tout genre confondus");
        case 'h' :
        printf("qui sont des hommes");
        case 'f' :
        printf("qui sont des femmes");
        case 'a' :
        printf("qui n'ont pas de genre précisé");
    }

    switch (answerp) {
        case 't' :
        printf("qui étaient concerné");
        case 'c' :
        printf("qui étaient conducteurs");
        case 'p' :
        printf("qui étaient passagés");
        case 'i' :
        printf("qui étaient pietons");
    }

    printf("soit %d personnes", population);
    
}