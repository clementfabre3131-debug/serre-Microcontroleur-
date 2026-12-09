#ifndef INC_HUMIDITE_H_
#define INC_HUMIDITE_H_

#include "stm32g0xx_hal.h"
#include <stdint.h>

#define HUMIDITE_VAL_AIR    2600U
#define HUMIDITE_VAL_EAU    1600U

void Humidite_Initialiser(ADC_HandleTypeDef *hadc);
void Humidite_Lire(ADC_HandleTypeDef *hadc, uint32_t *valeur_brute, uint8_t *pourcentage);

#endif