#pragma once

#include "load.h"
#include <stdio.h>

//Male[0] is the number of male, 1 is the number of male drivers, 2 is passengers and 3 is pedestrian


typedef struct chainon{
  int age;
  int Male[4], Female[4], Others[4];
  struct chainon *next;
}chainon;

chainon* creationchainon(int a);

chainon* insertiondebut(chainon* pnext, int a, CarCrashCSVRow* row);

chainon* insertmillieu(chainon* pnext, int a, CarCrashCSVRow* row);

chainon* destrfirst(chainon* pnext);

void DataSorting(chainon* chain, CarCrashCSVRow* ligne);

int searchforvalue(chainon*chain, int a);

float statisticsFemale(chainon*chain, int age);

float statisticsMale(chainon*chain, int age);

float statisticsOthers(chainon*chain, int age);

int getDrivers(chainon*chain, int age);

int getPassangers(chainon*chain, int age);

int getPedestrian(chainon*chain, int age);

int useryear(CarCrashCSVRow* ligne);

chainon *load_Chain(FILE *file);

void AgeDisplay(chainon*chain);

void closing(chainon* chain);

chainon* insertfin(chainon* pnext, int a, CarCrashCSVRow* row);