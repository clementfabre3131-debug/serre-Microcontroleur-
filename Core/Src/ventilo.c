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

void Ventilo_ChangerSeuil(Ventilo_HandleTypeDef *hventilo, float nouveau_seuil_c)
{
    hventilo->seuil_on_c = nouveau_seuil_c;
}

uint8_t Ventilo_MettreAJour(Ventilo_HandleTypeDef *hventilo, float temperature_c)
{
    /* Active dès que la température atteint le seuil (>=) */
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