#pragma once

#include "main.h"

extern double SR04_distance;

void SR04_init(TIM_HandleTypeDef *htim);

void SR04_read(void);
