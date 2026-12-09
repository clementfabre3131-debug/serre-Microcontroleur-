#include "boutons.h"

/* Variables pour memoriser l'ancien etat des boutons (evite les doubles clics) */
int ancien_etat_auto = 1;
int ancien_etat_manuel = 1;

int bouton_auto_appuye(void)
{
    int etat_actuel = HAL_GPIO_ReadPin(PORT_BOUTON_AUTO, PIN_BOUTON_AUTO);
    int appuye = 0;

    /* Sur le Grove Dual Button, un appui donne 0 (GPIO_PIN_RESET) */
    if (etat_actuel == 0 && ancien_etat_auto == 1)
    {
        HAL_Delay(50); /* Anti-rebond simple */
        appuye = 1;
    }

    ancien_etat_auto = etat_actuel;
    return appuye;
}

int bouton_manuel_appuye(void)
{
    int etat_actuel = HAL_GPIO_ReadPin(PORT_BOUTON_MANUEL, PIN_BOUTON_MANUEL);
    int appuye = 0;

    if (etat_actuel == 0 && ancien_etat_manuel == 1)
    {
        HAL_Delay(50); /* Anti-rebond simple */
        appuye = 1;
    }

    ancien_etat_manuel = etat_actuel;
    return appuye;
}