#include <stdio.h>
#include <stdlib.h>
#include "load.h"

// LINE IS THE MAGICAL FUNCTION, IT NEEDS TO BE CHANGED BEFORE ANY TEST !!!!!

typedef struct chainon{
  int age;
  int NbtMan, NbtFemale, NbtOthers, NbtDriver, NbtPassanger, NbtPedestrian;
  struct chainon *next;
}chainon;

//this create the chain and set the stats to 0. Nbts must be added with a +1 whenever it changes.
chainon* creationchainon(int a){
  chainon *c = malloc(sizeof(chainon));
  if (!c) exit(100);
  c->age = a;
  c->NbtMan=0;
  c->NbtFemale=0;
  c->NbtOthers=0;
  c->NbtDriver=0;
  c->NbtPassanger=0;
  c->NbtPedestrian=0;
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
chainon* destrfirst(chainon* pfirst){
  chainon*premier=pfirst;
  pfirst=pfirst->next;
  free(premier);
  return pfirst;
} 

//basic implementation fonction
chainon* destrfin(chainon* pnext){
  chainon *iterateur = pnext;
  if (pnext == NULL){
    return pnext;
  }
  if (pnext->next == NULL){
    chainon*destruct=pnext;
    pnext = NULL;
    free(destruct);
    return pnext;
  }
  while (iterateur->next->next != NULL){
    iterateur = iterateur->next;
  }
  chainon*destruct=iterateur->next;
  iterateur->next=NULL;
  free(destruct);
  return pnext;
}

void DataSorting(const BulkLoadedCarCrashCSVRow *const ligne, chainon* chain) {
  if (chain==NULL){
    exit(103);
  }
  //store the values of the person in variables
  int genderline=ligne->gender;
  int typeline=ligne->user_type;
  
  //sort it in the main chain. adds +1 to the gender count
  if (genderline=1){
    chain->NbtMan=chain->NbtMan+1;
  }
  if (genderline=2){
    chain->NbtFemale=chain->NbtFemale+1;
  }
  if (genderline!=1&&genderline!=2){
    chain->NbtOthers=chain->NbtOthers+1;
  }
  
  //sort it in the main chain. adds +1 to the type count 
  if (typeline=1){
    chain->NbtMan=chain->NbtMan+1;
  }
  if (typeline=2){
    chain->NbtMan=chain->NbtMan+1;
  }
  if (typeline=3){
    chain->NbtMan=chain->NbtMan+1;
  }
}

//get the stats in % of the people by gender.

float statisticsf(int fdata, int hdata){
  int total=fdata+hdata;
  return((fdata/total)*100);
}

float statisticsh(int fdata, int hdata){
  int total=fdata+hdata;
  return((hdata/total)*100);
}


