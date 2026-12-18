#include "pompe.h"

// Vérification des broches obligatoires
static bool Pompe_EstHandleValide(const Pompe_Handle_t *hpompe)
{
    if ((hpompe == NULL) || (hpompe->in1_port == NULL) || (hpompe->in2_port == NULL)) {
        return false;
    }
    return true;
}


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

    // Paramètres par défaut au démarrage
    hpompe->seuil_bas  = POMPE_SEUIL_HUM_BAS_DEFAUT;
    hpompe->seuil_haut = POMPE_SEUIL_HUM_HAUT_DEFAUT;
    hpompe->mode       = POMPE_MODE_AUTO;
    hpompe->etat       = POMPE_ETAT_OFF;

    // Arrêt des sorties au démarrage par sécurité 
    return Pompe_Eteindre(hpompe);
}

// Pilotage du pont en H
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

Pompe_Status_t Pompe_Allumer(Pompe_Handle_t *hpompe)
{
    return Pompe_SetEtat(hpompe, POMPE_ETAT_ON);
}

Pompe_Status_t Pompe_Eteindre(Pompe_Handle_t *hpompe)
{
    return Pompe_SetEtat(hpompe, POMPE_ETAT_OFF);
}

// Inverse l'état courant mémorisé dans le handle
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

Pompe_Status_t Pompe_SetSeuils(Pompe_Handle_t *hpompe, float seuil_bas, float seuil_haut)
{
    if (!Pompe_EstHandleValide(hpompe)) {
        return POMPE_ERR_PARAM;
    }

    // Contrôle les bornes autorisées et seuil_bas <= seuil_haut
    if ((seuil_bas < POMPE_HUMIDITE_MIN_PCT) || (seuil_haut > POMPE_HUMIDITE_MAX_PCT) || (seuil_bas > seuil_haut)) {
        return POMPE_ERR_PARAM;
    }

    hpompe->seuil_bas  = seuil_bas;
    hpompe->seuil_haut = seuil_haut;
    return POMPE_OK;
}

// Calcule seuil_bas et seuil_haut centrés autour de la consigne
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

    // Saturation aux bornes autorisées si la bande dépasse [MIN, MAX]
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

Pompe_Status_t Pompe_RegulerHumidite(Pompe_Handle_t *hpompe, float humidite_pct)
{
    if (!Pompe_EstHandleValide(hpompe)) {
        return POMPE_ERR_PARAM;
    }

    // Rejet d'une mesure hors bornes (ou NaN via comparaison inversée)
    if (!(humidite_pct >= POMPE_HUMIDITE_MIN_PCT) || !(humidite_pct <= POMPE_HUMIDITE_MAX_PCT)) {
        return POMPE_ERR_PARAM;
    }

    // En mode manuel, la régulation automatique n'écrase pas la commande utilisateur
    if (hpompe->mode != POMPE_MODE_AUTO) {
        return POMPE_OK;
    }

    // Régulation tout-ou-rien (ON/OFF) avec hystérésis
    if (humidite_pct <= hpompe->seuil_bas) {
        if (hpompe->etat != POMPE_ETAT_ON) {
            return Pompe_Allumer(hpompe);
        }
    } else if (humidite_pct >= hpompe->seuil_haut) {
        if (hpompe->etat != POMPE_ETAT_OFF) {
            return Pompe_Eteindre(hpompe);
        }
    }

    // Entre seuil_bas et seuil_haut (zone morte), l'état actuel est conservé
    return POMPE_OK;
}

Pompe_Etat_t Pompe_GetEtat(const Pompe_Handle_t *hpompe)
{
    if (hpompe == NULL) {
        return POMPE_ETAT_OFF;
    }
    return hpompe->etat;
}

Pompe_Mode_t Pompe_GetMode(const Pompe_Handle_t *hpompe)
{
    if (hpompe == NULL) {
        return POMPE_MODE_AUTO;
    }
    return hpompe->mode;
}

bool Pompe_EstActive(const Pompe_Handle_t *hpompe)
{
    return (Pompe_GetEtat(hpompe) == POMPE_ETAT_ON);
}