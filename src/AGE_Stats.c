#include <stdio.h>
#include <stdlib.h>
#include "load.h"
#include "AGE_DATA.c"

//get the stats in % of the people by gender.

float statisticsFemale(chainon*chain, int age){
//placement on the right chain for the right age
  if (chain == NULL){
    exit(104);
  }
  for(int i = 0, i<=age, i++){
    if (chain->next == NULL){
      exit(104);
    }
    chain=chain->next;
  }
//calculation of the statistics
  int total=chain->Male[0]+chain->Female[0]+Chain->Others[0];
  return((chain->Female[0]/total)*100);
}

//same as precedent
float statisticsMale(chainon*chain, int age){
  if (chain == NULL){
    exit(104);
  }
  for(int i = 0, i<=age, i++){
    if (chain->next == NULL){
      exit(104);
    }
    chain=chain->next;
  }
  int total=chain->Male[0]+chain->Female[0]+Chain->Others[0];
  return((chain->Male[0]/total)*100);
}

//same as precedent
float statisticsOthers(chainon*chain, int age){
  if (chain == NULL){
    exit(104);
  }
  for(int i = 0, i<=age, i++){
    if (chain->next == NULL){
      exit(104);
    }
    chain=chain->next;
  }
  int total=chain->Male[0]+chain->Female[0]+Chain->Others[0];
  return((chain->Others[0]/total)*100);
}

