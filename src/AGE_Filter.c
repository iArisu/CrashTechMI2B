#include <stdio.h>
#include <stdlib.h>
#include "load.h"
#include "AGE.h"

//get only the drivers, no matter the gender
int getDrivers(chainon*chain, int age){
  if (chain == NULL){
    exit(104);
  }
  for(int i = 0; i<=age; i++){
    if (chain->next == NULL){
      exit(104);
    }
    chain=chain->next;
  }
  return(chain->Male[1]+chain->Female[1]+chain->Others[1]);
}

//get only the Passangers, no matter the gender
int getPassangers(chainon*chain, int age){
  if (chain == NULL){
    exit(104);
  }
  for(int i = 0; i<=age; i++){
    if (chain->next == NULL){
      exit(104);
    }
    chain=chain->next;
  }
  return(chain->Male[2]+chain->Female[2]+chain->Others[2]);
}

//get only the Pedestrian, no matter the gender
int getPedestrian(chainon*chain, int age){
  if (chain == NULL){
    exit(104);
  }
  for(int i = 0; i<=age; i++){
    if (chain->next == NULL){
      exit(104);
    }
    chain=chain->next;
  }
  return(chain->Male[3]+chain->Female[3]+chain->Others[3]);
}

