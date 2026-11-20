#pragma once

#include <stdio.h>

typedef struct chainon{
  int age;
  int Male[4], Female[4], Others[4];
  struct chainon *next;
}chainon;

chainon* creationchainon(int a);

chainon* insertiondebut(chainon* pnext, int a);

chainon* insertfin(chainon* pnext, int a);

chainon* destrfirst(chainon* pfirst);

chainon* destrfin(chainon* pnext);

void DataSorting(const BulkLoadedCarCrashCSVRow *const ligne, chainon* chain);

float statisticsFemale(chainon*chain, int age);

float statisticsMale(chainon*chain, int age);

float statisticsOthers(chainon*chain, int age);

int getDrivers(chainon*chain, int age);

int getPassangers(chainon*chain, int age);

int getPedestrian(chainon*chain, int age);

int useryear(const BulkLoadedCarCrashCSVRow *const ligne)

void AgeAffichage()
