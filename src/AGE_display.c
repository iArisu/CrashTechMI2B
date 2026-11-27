#include "AGE.h"
#include <stdio.h>
#include <stdlib.h>

void AgeDisplay(chainon*chain){

    if (chain==NULL) {
        printf ("la chaine ne c'est pas compilé."); 
        exit (110);
    }

    printf("voulez vous ajouter des filtres ? o (oui) / n (non) \n");
    char answerf;
    char answerg='t';
    char answerp='t';
    if (scanf("%c", &answerf) != 1) {
        printf("erreur sur le scan du choix de filtre\n");
        exit(109);
    }

    if (answerf=='o'){
        printf("filtre 1. genre. quel est le genre des victimes que vous shouaitez consulter ? h (homme) / f (femme) / a (autre) / t (tous) \n");

        if (scanf("%c", &answerg) != 1) {
        printf("erreur sur le scan du genre\n");
        exit(107);
    }

        printf("filtre 2. emplacement. quel est la place des victimes que vous shouaitez consultez ? c (conducteur) / p (passagé) / i (pieton) / t (tout) \n");

        if (scanf("%c", &answerp) != 1) {
        printf("erreur sur le scan de la position\n");
        exit(108);
    }
    }

    else {
        printf("vous avez choisis de ne pas metre de filtres\n");
    }

    printf("quel age de victimes shouaitez vous consulter ?\n");

    int age=0;

    if (scanf("%d", &age) != 1) {
        printf("erreur sur le scan du nombre\n");
        printf("%d", scanf("%d", &age));
        exit(106);
    }

    printf("vous avez choisi de lire les informations pour les personnes ayant %d ans.\n", age);

    chainon* itterateur = chain;

    while (itterateur != NULL && age != itterateur->age){
        if (itterateur->next==NULL){
            printf("aucune data pour %d\n", age);
            exit(1000);
        }
        itterateur=itterateur->next;
    }

    int emplacement=0;

    switch (answerp) {
        case 't' :
        emplacement = 0;
        break;
        case 'c' :
        emplacement = 1;
        break;
        case 'p' :
        emplacement = 2;
        break;
        case 'i' :
        emplacement = 3;
        break;
    }

    int population=0;

    switch (answerg) {
        case 't' :
        population=itterateur->Male[emplacement]+itterateur->Female[emplacement]+itterateur->Others[emplacement];
        break;
        case 'h' :
        population=itterateur->Male[emplacement];
        break;
        case 'f' :
        population=itterateur->Female[emplacement];
        break;
        case 'a' :
        population=itterateur->Others[emplacement];
        break;
    }

    int total = itterateur->Male[0]+itterateur->Female[0]+itterateur->Others[0];

    float pourcentage = ((float)population)/((float)total);

    printf("il y a %f des victimes ", pourcentage);

    switch (answerg) {
        case 't' :
        printf("tout genre confondus");
        break;
        case 'h' :
        printf("qui sont des hommes");
        break;
        case 'f' :
        printf("qui sont des femmes");
        break;
        case 'a' :
        printf("qui n'ont pas de genre précisé");
        break;
    }

    switch (answerp) {
        case 't' :
        printf("qui étaient concerné");
        break;
        case 'c' :
        printf("qui étaient conducteurs");
        break;
        case 'p' :
        printf("qui étaient passagés");
        break;
        case 'i' :
        printf("qui étaient pietons");
        break;
    }

    printf("soit %d personnes \n", population);
    
}