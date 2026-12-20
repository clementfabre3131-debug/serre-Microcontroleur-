#include "LDR.h"

// État de la LED : 0 = éteinte, 1 = allumée
static int led_etat = 0;

// Éteint la LED au démarrage
void LDR_Initialiser(void)
{
    LDR_EteindreLED();
}

// Lit la LDR sur l'ADC et retourne un pourcentage (0 à 100 %)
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

// Régule la LED avec hystérésis selon la luminosité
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

// Allume la LED
void LDR_AllumerLED(void)
{
    HAL_GPIO_WritePin(LDR_LED_PORT, LDR_LED_PIN, GPIO_PIN_SET);
    led_etat = 1;
}

// Éteint la LED
void LDR_EteindreLED(void)
{
    HAL_GPIO_WritePin(LDR_LED_PORT, LDR_LED_PIN, GPIO_PIN_RESET);
    led_etat = 0;
}

// Inverse l'état de la LED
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

// Retourne l'état actuel de la LED
int LDR_EstLEDAllumee(void)
{
    return led_etat;
}