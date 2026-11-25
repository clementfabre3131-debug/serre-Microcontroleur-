#ifndef INC_HUMIDITE_H_
#define INC_HUMIDITE_H_

#include "stm32g0xx_hal.h"
#include <stdint.h>

#define HUMIDITE_VAL_AIR    2800U
#define HUMIDITE_VAL_EAU    1200U

void Humidite_Initialiser(ADC_HandleTypeDef *hadc);
float Humidite_LirePourcentage(ADC_HandleTypeDef *hadc);

#endif