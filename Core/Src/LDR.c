#include "LDR.h"

static int led_etat = 0; /* 0 = Eteinte, 1 = Allumee */

void LDR_Initialiser(void)
{
    LDR_EteindreLED();
}

int LDR_LirePourcentage(ADC_HandleTypeDef *hadc)
{
    uint32_t valeur_adc = 0;
    int pourcentage = 0;

    if (HAL_ADC_Start(hadc) == HAL_OK)
    {
        if (HAL_ADC_PollForConversion(hadc, 10) == HAL_OK)
        {
            valeur_adc = HAL_ADC_GetValue(hadc);
            pourcentage = (int)((valeur_adc * 100U) / 4095U);
        }
        HAL_ADC_Stop(hadc);
    }

    return pourcentage;
}

void LDR_RegulerAuto(int lumiere_pct, int seuil)
{
    if (lumiere_pct <= seuil)
    {
        LDR_AllumerLED();
    }
    else if (lumiere_pct >= (seuil + LDR_HYSTERESIS))
    {
        LDR_EteindreLED();
    }
}

void LDR_AllumerLED(void)
{
    HAL_GPIO_WritePin(LDR_LED_PORT, LDR_LED_PIN, GPIO_PIN_SET);
    led_etat = 1;
}

void LDR_EteindreLED(void)
{
    HAL_GPIO_WritePin(LDR_LED_PORT, LDR_LED_PIN, GPIO_PIN_RESET);
    led_etat = 0;
}

void LDR_BasculerLED(void)
{
    if (led_etat == 0)
    {
        LDR_AllumerLED();
    }
    else
    {
        LDR_EteindreLED();
    }
}

int LDR_EstLEDAllumee(void)
{
    return led_etat;
}