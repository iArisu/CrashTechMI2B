#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "load.h"
#include "AGE.h"
#include "main.h"



AgeDataNode *age_data_load(FILE *file);
void age_data_free(AgeDataNode *list);

void age_data_display(AgeDataNode *list);



int main_agedata(FILE *file) {
    AgeDataNode *list = age_data_load(file);
    
    age_data_display(list);
    //age_data_free(list);

    return EXIT_SUCCESS; 
}


//Male[0] is the number of male, 1 is the number of male drivers, 2 is passengers and 3 is pedestrian
//this create the chain and set the stats to 0. Nbts must be added with a +1 whenever it changes.
AgeDataNode *age_data_create_node(int8_t age) {
    AgeDataNode *node = calloc(1, sizeof(AgeDataNode));
    if (node == NULL) {
        exit(100);
    }

    node->age = age;
    return node;
}

//basic implementation fonction
AgeDataNode* insertiondebut(AgeDataNode* pnext, int a, CarCrashCSVRow* row){
  AgeDataNode*first=age_data_create_node(a);
  if (first==NULL){
    exit(101);
    }
  first->next=pnext;
  DataSorting(first, row);
  return first;
}

//basic implementation fonction
AgeDataNode* insertfin(AgeDataNode* pnext, int a, CarCrashCSVRow* row){
  AgeDataNode *last = age_data_create_node(a);
  if (last == NULL) {
    exit(102);
  }
  
  if (pnext == NULL) {
    pnext = last;
  }
  else {
    AgeDataNode *iterateur = pnext;
    AgeDataNode *precedent = pnext;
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
AgeDataNode* insertmillieu(AgeDataNode* pnext, int a, CarCrashCSVRow* row){
  if (pnext == NULL) {
    exit(105);
  }
  if (pnext->next == NULL) {
    exit(106);
  }
  
  AgeDataNode *itterateur = pnext;
  AgeDataNode *itterateurp = pnext;
  
  while (a<itterateur->age){
    itterateurp=itterateur;
    itterateur=itterateur->next;
  }
  
  AgeDataNode*new=age_data_create_node(a);
  new->next=itterateur;
  itterateurp->next=new;
  DataSorting(new, row);
  return(pnext);
}

//searches for the right value. 
int searchforvalue(AgeDataNode*chain, int a){
  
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
  
  AgeDataNode *itterateur = chain;
  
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
AgeDataNode* destrfirst(AgeDataNode* pfirst){
  AgeDataNode*premier=pfirst;
  pfirst=pfirst->next;
  free(premier);
  return pfirst;
} 

void DataSorting(AgeDataNode* node, CarCrashCSVRow* row) {
    if (node==NULL){
        exit(103);
    } 

    GenderStatistics *info;
    if (row->gender == 1) {
        info = &node->males;
    } else if (row->gender == 2) {
        info = &node->females;
    } else {
        info = &node->others;
    }

    // sort it in the main chain. adds +1 to the gender count and to the type count for each genders

    info->total_count++;
    if (row->user_type == 1) {
       info->driver_count++;
    } else if (row->user_type == 2) {
       info->passenger_count++;
    } else if (row->user_type == 3) {
       info->pedestrian_count++;
    }
}

int user_age(CarCrashCSVRow ligne) {
    if (ligne.birth_year == 0) return -1;
    if (ligne.year == 0) return -2;
  return((int)ligne.year - (int)ligne.birth_year);
}

AgeDataNode *age_data_load(FILE *file) {

    printf("data en compilations\n");
    CarCrashCSVRow row;

    AgeDataNode *list = NULL;
        
    while (read_crash_row(file, &row)) {
        int age = user_age(row);
        AgeDataNode *found = age_data_find_age(list, age);

        if (found == NULL) {
            AgeDataNode *new = age_data_create_node(age);
            if (list == NULL || list->age > age) { // ascending order
                new->next = list;
                list = new;
            } else {
                AgeDataNode *iter = list;
                while (iter != NULL && iter->next != NULL) {
                    if (iter->next->age > age) {
                        break;
                    }
                    iter = iter->next;
                }
                new->next = iter->next;
                iter->next = new;
            }

            found = new;
        }

        DataSorting(found, &row);
    }

    return (list);
}