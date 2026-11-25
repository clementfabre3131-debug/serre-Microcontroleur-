#include "humidite.h"

void Humidite_Initialiser(ADC_HandleTypeDef *hadc)
{
    HAL_ADCEx_Calibration_Start(hadc);
}

void Humidite_Lire(ADC_HandleTypeDef *hadc, uint32_t *valeur_brute, uint8_t *pourcentage)
{
    uint32_t pct = 0;

    if (HAL_ADC_Start(hadc) == HAL_OK)
    {
        if (HAL_ADC_PollForConversion(hadc, 10) == HAL_OK)
        {
            *valeur_brute = HAL_ADC_GetValue(hadc);

            if (*valeur_brute >= HUMIDITE_VAL_AIR) {
                pct = 0;
            }
            else if (*valeur_brute <= HUMIDITE_VAL_EAU) {
                pct = 100;
            }
            else {
                pct = (100U * (HUMIDITE_VAL_AIR - *valeur_brute))
                      / (HUMIDITE_VAL_AIR - HUMIDITE_VAL_EAU);
            }
            *pourcentage = (uint8_t)pct;
        }

        HAL_ADC_Stop(hadc);
    }
}