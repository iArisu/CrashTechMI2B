#include <stdio.h>
#include <stdlib.h>
#include "load.h"
#include "AGE.h"
#include "main.h"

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
chainon* insertiondebut(chainon* pnext, int a, CarCrashCSVRow* row){
  chainon*first=creationchainon(a);
  if (first==NULL){
    exit(101);
    }
  first->next=pnext;
  DataSorting(first, row);
  return first;
}

//basic implementation fonction
chainon* insertfin(chainon* pnext, int a, CarCrashCSVRow* row){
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
  DataSorting(last, row);
  return pnext;
}

//basic implementation fonction
chainon* insertmillieu(chainon* pnext, int a, CarCrashCSVRow* row){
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
  DataSorting(new, row);
  return(pnext);
}

//searches for the right value. 
int searchforvalue(chainon*chain, int a){
  
  if (chain == NULL) {
    return(-1);
  }
  
  if (chain->next == NULL){
      if (a==chain->age){
        return(1);
      }
        if (a<chain->age){
        return(0);
     }
        if (a>chain->age){
       return(-2);
     }
  }
  
  int b=0;
  
  if (a<=chain->age){
      if (a==chain->age){
      return(1);
    }
      if (a<chain->age){
      return(0);
    }
  }
  
  chainon *itterateur = chain;
  
  while (a<=itterateur->age){
    if (itterateur->next!=NULL){
      itterateur=itterateur->next;
      b++;
      }
    else{
      return(-2);
    }
  }
  if (a==itterateur->age){
    return(b);
  }
  if (a<itterateur->age){
    return(-3);
  }
  return(-4);
}

//basic implementation fonction
chainon* destrfirst(chainon* pfirst){
  chainon*premier=pfirst;
  pfirst=pfirst->next;
  free(premier);
  return pfirst;
} 

void DataSorting(chainon* chain, CarCrashCSVRow* ligne) {
  if (chain==NULL){
    exit(103);
  }  
  //sort it in the main chain. adds +1 to the gender count and to the type count for each genders
  if (ligne->gender==1){
    chain->Male[0]++;
    if (ligne->type==1){
       chain->Male[1]++;
    }
    if (ligne->type==2){
       chain->Male[2]++;
    }
    if (ligne->type==3){
       chain->Male[3]++;
    }
  }
  if (ligne->gender==2){
    chain->Female[0]++;
    if (ligne->type==1){
       chain->Female[1]++;
    }
    if (ligne->type==2){
       chain->Female[2]++;
    }
    if (ligne->type==3){
       chain->Female[3]++;
    }
  }
  else{
    chain->Others[0]++;
    if (ligne->type==1){
       chain->Others[1]++;
    }
    if (ligne->type==2){
       chain->Others[2]++;
    }
    if (ligne->type==3){
       chain->Others[3]++;
    }
  }
}

int useryear(CarCrashCSVRow* ligne){
  return((int)ligne->year-(int)ligne->birth_year);
}

chainon *load_Chain(FILE *file) {

  printf("data en compilations\n");
  CarCrashCSVRow row;

  chainon*chain=NULL;
    
  while (read_crash_row(file, &row)) {
    int age = useryear(&row);
    int position = searchforvalue(chain, age);
        
    //cas ou la chaine est vide
    if (position == -1){
      chain=creationchainon(age);
      DataSorting(chain, &row);
    }
        
    //cas ou le chainon existe deja
    if (position >= 1){
      chainon*itterateur = chain;
      for (int i=0; i<=position; i++){
        itterateur=itterateur->next;
      }
      printf("%d ",age);
      DataSorting(itterateur, &row);
    }
        
    //cas ou la chaine n'est pas vide mais le chainon n'existe pas
    if (position <= 0){
      if (position == 0){
        printf("%d ",age);
        chain=insertiondebut(chain, age, &row);          
      }
          
      if (position == -2){
        printf("%d ",age);
        chain=insertfin(chain, age, &row);          
      }
          
      if (position == -3){
        printf("%d ",age);
        chain=insertmillieu(chain, age, &row);          
      }
    }
  }
    return (chain);
}


int main_agedata(FILE *file) {
  chainon* chain;
  chain = load_Chain(file);
  AgeDisplay(chain);
  return EXIT_SUCCESS; 
}
