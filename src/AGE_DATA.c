#include <stdio.h>
#include <stdlib.h>
#include "load.h"

// LINE IS THE MAGICAL FUNCTION, IT NEEDS TO BE CHANGED BEFORE ANY TEST !!!!!
//Male[0] is the number of male, 1 is the number of male drivers, 2 is passengers and 3 is pedestrian
typedef struct chainon{
  int age;
  int Male[4], Female[4], Others[4];
  struct chainon *next;
}chainon;

//this create the chain and set the stats to 0. Nbts must be added with a +1 whenever it changes.
chainon* creationchainon(int a){
  chainon *c = malloc(sizeof(chainon));
  if (!c) exit(100);
  c->age = a;
  
  c->Male[0]=0;
  c->Male[1]=0;
  c->Male[2]=0;
  c->Male[3]=0;
  
  c->Female[0]=0;
  c->Female[1]=0;
  c->Female[2]=0;
  c->Female[3]=0;
  
  c->Others[0]=0;
  c->Others[1]=0;
  c->Others[2]=0;
  c->Others[3]=0;
  
  c->next = NULL;
  return c;
}

//basic implementation fonction
chainon* insertiondebut(chainon* pnext, int a){
  chainon*first=creationchainon(a);
  if (first==NULL){
    exit(101);
    }
  first->next=pnext;
  return first;
}

//basic implementation fonction
chainon* insertfin(chainon* pnext, int a){
  chainon *last = creationchainon(a);
  if (last == NULL) {
    exit(102);
  }
  
  if (pnext == NULL) {
    pnext = last;
  }
  else {
    chainon *iterateur = pnext;
    chainon *precedent = pnext;
    while (iterateur != NULL){
      precedent = iterateur;
      iterateur = iterateur->next;
    }
    precedent->next = last;
  }
  return pnext;
}

//basic implementation fonction
chainon* insertminnieu(chainon* pnext, int a){
  if (pnext == NULL) {
    exit(105);
  }
  if (pnext->next == NULL) {
    exit(106);
  }
  
  chainon *itterateur = pnext;
  chainon *itterateurp = pnext;
  
  while (a<itterateur->age){
    itterateurp=itterateur;
    itterateur=itterateur->next;
  }
  
  chainon*new=creationchainon(a);
  new->next=itterateur;
  itterateurp->next=new;
}

//searches for the right value. -1 if failled, 0 if before 1st value, 1 if first value, 2 if between first and last and 3 if after last
int searchforvalue(chainon*chain, int a){
  if (chain == NULL) {
    exit(105);
  }
  if (chain->next == NULL) {
    exit(106);
  }
  if (a<=chain->age){
    if (a==chain->age){
      return(1);
    }
    else{
      return(0);
    }
  }
  
  chainon *itterateur = chain;
  
  while (a<=itterateur->age){
    if (itterateur->next!=NULL){
      itterateur=itterateur->next;
      }
    else{
      return(3);
    }
  }
  if (a==itterateur->age){
    return(1);
  }
  if (a<itterateur->age){
    return(2);
  }
  return(-1);
}

//basic implementation fonction
chainon* destrfirst(chainon* pfirst){
  chainon*premier=pfirst;
  pfirst=pfirst->next;
  free(premier);
  return pfirst;
} 

void DataSorting(const BulkLoadedCarCrashCSVRow *const ligne, chainon* chain) {
  if (chain==NULL){
    exit(103);
  }  
  //sort it in the main chain. adds +1 to the gender count and to the type count for each genders
  if (ligne->gender==1){
    chain->Male[0]++;
    if (ligne->user_type==1){
       chain->Male[1]++;
    }
    if (ligne->user_type==2){
       chain->Male[2]++;
    }
    if (ligne->user_type==3){
       chain->Male[3]++;
    }
  }

  if (ligne->gender==2){
    chain->Female[0]++;
    if (ligne->user_type==1){
       chain->Female[1]++;
    }
    if (ligne->user_type==2){
       chain->Female[2]++;
    }
    if (ligne->user_type==3){
       chain->Female[3]++;
    }
  }
  else{
    chain->Others[0]++;
    if (ligne->user_type==1){
       chain->Others[1]++;
    }
    if (ligne->user_type==2){
       chain->Others[2]++;
    }
    if (ligne->user_type==3){
       chain->Others[3]++;
    }
  }
}

int useryear(const BulkLoadedCarCrashCSVRow *const ligne){
  return(ligne->year-ligne->birth_year);
}


