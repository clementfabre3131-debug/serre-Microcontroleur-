#include "ventilo.h"

void Ventilo_Initialiser(Ventilo_HandleTypeDef *hventilo)
{
    hventilo->port         = VENTILO_GPIO_PORT;
    hventilo->pin          = VENTILO_GPIO_PIN;
    hventilo->seuil_on_c   = VENTILO_SEUIL_ON_C;
    hventilo->hysteresis_c = VENTILO_HYSTERESIS_C;
    hventilo->est_actif    = 0U;

    HAL_GPIO_WritePin(hventilo->port, hventilo->pin, GPIO_PIN_RESET);
}

uint8_t Ventilo_MettreAJour(Ventilo_HandleTypeDef *hventilo, float temperature_c)
{
    /* Active dès 23.0°C inclus (>=) */
    if (temperature_c >= hventilo->seuil_on_c)
    {
        hventilo->est_actif = 1U;
        HAL_GPIO_WritePin(hventilo->port, hventilo->pin, GPIO_PIN_SET);
    }
    else if (temperature_c <= (hventilo->seuil_on_c - hventilo->hysteresis_c))
    {
        hventilo->est_actif = 0U;
        HAL_GPIO_WritePin(hventilo->port, hventilo->pin, GPIO_PIN_RESET);
    }

    return hventilo->est_actif;
}