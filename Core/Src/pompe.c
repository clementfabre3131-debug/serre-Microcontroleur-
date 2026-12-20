#include "pompe.h"

// Vérifie que le handle et les broches obligatoires sont valides
static bool Pompe_EstHandleValide(const Pompe_Handle_t *hpompe)
{
    if ((hpompe == NULL) || (hpompe->in1_port == NULL) || (hpompe->in2_port == NULL)) {
        return false;
    }
    return true;
}

// Initialise les broches du pont en H, les paramètres par défaut et éteint la pompe
Pompe_Status_t Pompe_Init(Pompe_Handle_t *hpompe,
                          GPIO_TypeDef *in1_port, uint16_t in1_pin,
                          GPIO_TypeDef *in2_port, uint16_t in2_pin,
                          GPIO_TypeDef *ena_port, uint16_t ena_pin)
{
    if ((hpompe == NULL) || (in1_port == NULL) || (in2_port == NULL)) {
        return POMPE_ERR_PARAM;
    }

    hpompe->in1_port   = in1_port;
    hpompe->in1_pin    = in1_pin;
    hpompe->in2_port   = in2_port;
    hpompe->in2_pin    = in2_pin;
    hpompe->ena_port   = ena_port;
    hpompe->ena_pin    = ena_pin;

    // Paramètres par défaut
    hpompe->seuil_bas  = POMPE_SEUIL_HUM_BAS_DEFAUT;
    hpompe->seuil_haut = POMPE_SEUIL_HUM_HAUT_DEFAUT;
    hpompe->mode       = POMPE_MODE_AUTO;
    hpompe->etat       = POMPE_ETAT_OFF;

    // Sécurité au démarrage
    return Pompe_Eteindre(hpompe);
}

// Pilote le pont en H pour allumer ou éteindre la pompe
Pompe_Status_t Pompe_SetEtat(Pompe_Handle_t *hpompe, Pompe_Etat_t etat)
{
    if (!Pompe_EstHandleValide(hpompe)) {
        return POMPE_ERR_PARAM;
    }

    if (etat == POMPE_ETAT_ON) {
        HAL_GPIO_WritePin(hpompe->in2_port, hpompe->in2_pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(hpompe->in1_port, hpompe->in1_pin, GPIO_PIN_SET);

        if (hpompe->ena_port != NULL) {
            HAL_GPIO_WritePin(hpompe->ena_port, hpompe->ena_pin, GPIO_PIN_SET);
        }

        hpompe->etat = POMPE_ETAT_ON;
    } else if (etat == POMPE_ETAT_OFF) {
        if (hpompe->ena_port != NULL) {
            HAL_GPIO_WritePin(hpompe->ena_port, hpompe->ena_pin, GPIO_PIN_RESET);
        }

        HAL_GPIO_WritePin(hpompe->in1_port, hpompe->in1_pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(hpompe->in2_port, hpompe->in2_pin, GPIO_PIN_RESET);

        hpompe->etat = POMPE_ETAT_OFF;
    } else {
        return POMPE_ERR_PARAM;
    }

    return POMPE_OK;
}

// Allume la pompe
Pompe_Status_t Pompe_Allumer(Pompe_Handle_t *hpompe)
{
    return Pompe_SetEtat(hpompe, POMPE_ETAT_ON);
}

// Éteint la pompe
Pompe_Status_t Pompe_Eteindre(Pompe_Handle_t *hpompe)
{
    return Pompe_SetEtat(hpompe, POMPE_ETAT_OFF);
}

// Inverse l'état actuel de la pompe
Pompe_Status_t Pompe_Basculer(Pompe_Handle_t *hpompe)
{
    if (!Pompe_EstHandleValide(hpompe)) {
        return POMPE_ERR_PARAM;
    }

    if (hpompe->etat == POMPE_ETAT_ON) {
        return Pompe_Eteindre(hpompe);
    }
    return Pompe_Allumer(hpompe);
}

// Bascule entre AUTO et MANUEL
Pompe_Status_t Pompe_SetMode(Pompe_Handle_t *hpompe, Pompe_Mode_t mode)
{
    if (!Pompe_EstHandleValide(hpompe)) {
        return POMPE_ERR_PARAM;
    }

    if ((mode != POMPE_MODE_AUTO) && (mode != POMPE_MODE_MANUEL)) {
        return POMPE_ERR_PARAM;
    }

    hpompe->mode = mode;
    return POMPE_OK;
}

// Définit les seuils bas et haut
Pompe_Status_t Pompe_SetSeuils(Pompe_Handle_t *hpompe, float seuil_bas, float seuil_haut)
{
    if (!Pompe_EstHandleValide(hpompe)) {
        return POMPE_ERR_PARAM;
    }

    // Vérifie les bornes et que seuil_bas <= seuil_haut
    if ((seuil_bas < POMPE_HUMIDITE_MIN_PCT) || (seuil_haut > POMPE_HUMIDITE_MAX_PCT) || (seuil_bas > seuil_haut)) {
        return POMPE_ERR_PARAM;
    }

    hpompe->seuil_bas  = seuil_bas;
    hpompe->seuil_haut = seuil_haut;
    return POMPE_OK;
}

// Calcule les seuils bas et haut autour d'une consigne
Pompe_Status_t Pompe_SetConsigneHysteresis(Pompe_Handle_t *hpompe, float consigne, float hysteresis)
{
    float demi_bande;
    float bas;
    float haut;

    if (!Pompe_EstHandleValide(hpompe)) {
        return POMPE_ERR_PARAM;
    }

    if ((consigne < POMPE_HUMIDITE_MIN_PCT) || (consigne > POMPE_HUMIDITE_MAX_PCT) || (hysteresis < 0.0f)) {
        return POMPE_ERR_PARAM;
    }

    demi_bande = hysteresis * 0.5f;
    bas  = consigne - demi_bande;
    haut = consigne + demi_bande;

    // Saturation aux bornes [MIN, MAX]
    if (bas < POMPE_HUMIDITE_MIN_PCT) {
        bas = POMPE_HUMIDITE_MIN_PCT;
    }
    if (haut > POMPE_HUMIDITE_MAX_PCT) {
        haut = POMPE_HUMIDITE_MAX_PCT;
    }

    hpompe->seuil_bas  = bas;
    hpompe->seuil_haut = haut;
    return POMPE_OK;
}

// Régule la pompe selon l'humidité en mode AUTO (avec hystérésis)
Pompe_Status_t Pompe_RegulerHumidite(Pompe_Handle_t *hpompe, float humidite_pct)
{
    if (!Pompe_EstHandleValide(hpompe)) {
        return POMPE_ERR_PARAM;
    }

    // Rejet d'une mesure hors bornes ou invalide (NaN)
    if (!(humidite_pct >= POMPE_HUMIDITE_MIN_PCT) || !(humidite_pct <= POMPE_HUMIDITE_MAX_PCT)) {
        return POMPE_ERR_PARAM;
    }

    // Ne fait rien en mode manuel
    if (hpompe->mode != POMPE_MODE_AUTO) {
        return POMPE_OK;
    }

    // Allume sous le seuil bas, éteint au-dessus du seuil haut
    if (humidite_pct <= hpompe->seuil_bas) {
        if (hpompe->etat != POMPE_ETAT_ON) {
            return Pompe_Allumer(hpompe);
        }
    } else if (humidite_pct >= hpompe->seuil_haut) {
        if (hpompe->etat != POMPE_ETAT_OFF) {
            return Pompe_Eteindre(hpompe);
        }
    }

    return POMPE_OK;
}

// Retourne l'état actuel de la pompe
Pompe_Etat_t Pompe_GetEtat(const Pompe_Handle_t *hpompe)
{
    if (hpompe == NULL) {
        return POMPE_ETAT_OFF;
    }
    return hpompe->etat;
}

// Retourne le mode actuel de la pompe
Pompe_Mode_t Pompe_GetMode(const Pompe_Handle_t *hpompe)
{
    if (hpompe == NULL) {
        return POMPE_MODE_AUTO;
    }
    return hpompe->mode;
}

// Retourne true si la pompe est allumée
bool Pompe_EstActive(const Pompe_Handle_t *hpompe)
{
    return (Pompe_GetEtat(hpompe) == POMPE_ETAT_ON);
}