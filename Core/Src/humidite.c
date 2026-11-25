#include "humidite.h"

void Humidite_Initialiser(ADC_HandleTypeDef *hadc)
{
    HAL_ADCEx_Calibration_Start(hadc);
}

float Humidite_LirePourcentage(ADC_HandleTypeDef *hadc)
{
    uint32_t valeur_brute = 0;
    float pourcentage = 0.0f;

    if (HAL_ADC_Start(hadc) == HAL_OK)
    {
        if (HAL_ADC_PollForConversion(hadc, 10) == HAL_OK)
        {
            valeur_brute = HAL_ADC_GetValue(hadc);

            if (valeur_brute >= HUMIDITE_VAL_AIR) {
                pourcentage = 0.0f;
            }
            else if (valeur_brute <= HUMIDITE_VAL_EAU) {
                pourcentage = 100.0f;
            }
            else {
                pourcentage = 100.0f * (float)(HUMIDITE_VAL_AIR - valeur_brute)
                                     / (float)(HUMIDITE_VAL_AIR - HUMIDITE_VAL_EAU);
            }
        }
        HAL_ADC_Stop(hadc);
    }

    return pourcentage;
}