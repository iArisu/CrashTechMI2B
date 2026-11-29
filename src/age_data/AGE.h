#pragma once

#include "load.h"
#include <stdint.h>
#include <stdio.h>

typedef enum GenderQuery_e {
    GENDER_MALE,
    GENDER_FEMALE,
    GENDER_OTHER,
    GENDER_ALL
} GenderQuery;

//Male[0] is the number of male, 1 is the number of male drivers, 2 is passengers and 3 is pedestrian

typedef struct GenderStatistics_s {
    int total_count;
    int driver_count;
    int passenger_count;
    int pedestrian_count;
} GenderStatistics;

typedef struct AgeDataNode_s{
    int8_t age;
    GenderStatistics males, females, others;

    struct AgeDataNode_s *next;
} AgeDataNode;


// Get the total number of injured.
int age_data_total_count(AgeDataNode *age_node, GenderQuery gender);
int age_data_driver_count(AgeDataNode *age_node, GenderQuery gender);
int age_data_passenger_count(AgeDataNode *age_node, GenderQuery gender);
int age_data_pedestrian_count(AgeDataNode *age_node, GenderQuery gender);

AgeDataNode *age_data_create_node(int8_t age);

AgeDataNode *insertiondebut(AgeDataNode* pnext, int a, CarCrashCSVRow* row);

AgeDataNode *insertmillieu(AgeDataNode* pnext, int a, CarCrashCSVRow* row);

AgeDataNode *destrfirst(AgeDataNode* pnext);

void DataSorting(AgeDataNode* chain, CarCrashCSVRow* ligne);

int searchforvalue(AgeDataNode*chain, int a);

float statisticsFemale(AgeDataNode*chain, int age);

float statisticsMale(AgeDataNode*chain, int age);

float statisticsOthers(AgeDataNode*chain, int age);

int getDrivers(AgeDataNode*chain, int age);

int getPassangers(AgeDataNode*chain, int age);

int getPedestrian(AgeDataNode*chain, int age);

int useryear(CarCrashCSVRow* ligne);

AgeDataNode *load_Chain(FILE *file);

void AgeDisplay(AgeDataNode*chain);

void closing(AgeDataNode* chain);

AgeDataNode* insertfin(AgeDataNode* pnext, int a, CarCrashCSVRow* row);

AgeDataNode *age_data_find_age(AgeDataNode *list, int age);
