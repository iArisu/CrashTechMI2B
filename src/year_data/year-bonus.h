#pragma once

#include <stdio.h>
#include <stdlib.h>
#include "year_data_crash.h"
#include "init_bonus.h"



yearBonus* bonusAcc(YearDataBucket* bucket, int16_t y1,yearBonus* Bonus);

yearBonus* bonusDeath(YearDataBucket* bucket, int16_t y1, yearBonus* bonus);

yearBonus* bonusUnharmed(YearDataBucket* bucket, int16_t y2, yearBonus* bonus);

yearBonus* bonusSlight(YearDataBucket* bucket, int16_t y3, yearBonus* bonus);

yearBonus* bonusSeverely(YearDataBucket* bucket, int16_t y4, yearBonus* bonus);


yearBonus* createBonus(YearDataBucket *bucket);