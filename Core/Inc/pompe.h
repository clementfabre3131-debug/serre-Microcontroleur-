#ifndef POMPE_H
#define POMPE_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32g0xx_hal.h"
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

// Seuil d'humidité (%) par défaut en dessous duquel la pompe s'active
#define POMPE_SEUIL_HUM_BAS_DEFAUT      (30.0f)

// Seuil d'humidité (%) par défaut au-dessus duquel la pompe s'arrête
#define POMPE_SEUIL_HUM_HAUT_DEFAUT     (45.0f)

// Bornes physiques d'humidité relative du sol (%)
#define POMPE_HUMIDITE_MIN_PCT          (0.0f)
#define POMPE_HUMIDITE_MAX_PCT          (100.0f)

typedef enum {
    POMPE_OK = 0,          // Opération réussie
    POMPE_ERR_PARAM,       // Paramètre invalide (pointeur NULL ou valeur hors bornes)
    POMPE_ERR_MODE         // Action non autorisée dans le mode courant
} Pompe_Status_t;

typedef enum {
    POMPE_ETAT_OFF = 0,    // Pompe arrêtée (OUT1 = 0, OUT2 = 0)
    POMPE_ETAT_ON  = 1     // Pompe active  (OUT1 = +, OUT2 = -)
} Pompe_Etat_t;

typedef enum {
    POMPE_MODE_AUTO   = 0, // Régulation automatique ON/OFF selon l'humidité
    POMPE_MODE_MANUEL = 1  // Pilotage manuel direct via l'interface utilisateur
} Pompe_Mode_t;

typedef struct {
    GPIO_TypeDef *in1_port;   // Port GPIO connecté à IN1 du L298N (ex: GPIOB)
    uint16_t      in1_pin;    // Broche GPIO connectée à IN1 (ex: GPIO_PIN_0)

    GPIO_TypeDef *in2_port;   // Port GPIO connecté à IN2 du L298N (ex: GPIOB)
    uint16_t      in2_pin;    // Broche GPIO connectée à IN2 (ex: GPIO_PIN_1)

    GPIO_TypeDef *ena_port;   // Port GPIO connecté à ENA (NULL si le cavalier ENA est laissé en place)
    uint16_t      ena_pin;    // Broche GPIO connectée à ENA (ignoré si ena_port == NULL)

    float         seuil_bas;  // Seuil d'activation de la pompe en mode AUTO (%)
    float         seuil_haut; // Seuil d'arrêt de la pompe en mode AUTO (%)

    Pompe_Mode_t  mode;       // Mode actif (AUTO ou MANUEL)
    Pompe_Etat_t  etat;       // État actuel de la pompe (OFF ou ON)
} Pompe_Handle_t;


Pompe_Status_t Pompe_Init(Pompe_Handle_t *hpompe,
                          GPIO_TypeDef *in1_port, uint16_t in1_pin,
                          GPIO_TypeDef *in2_port, uint16_t in2_pin,
                          GPIO_TypeDef *ena_port, uint16_t ena_pin);

// Pilote directement l'état ON/OFF de la pompe sur le pont en H L298N.
Pompe_Status_t Pompe_SetEtat(Pompe_Handle_t *hpompe, Pompe_Etat_t etat);

// Active la pompe (ON : IN1=1, IN2=0, ENA=1 si utilisé).
Pompe_Status_t Pompe_Allumer(Pompe_Handle_t *hpompe);

// Arrête la pompe (OFF : IN1=0, IN2=0, ENA=0 si utilisé).
Pompe_Status_t Pompe_Eteindre(Pompe_Handle_t *hpompe);

// Inverse l'état courant de la pompe (pratique pour un bouton manuel).
Pompe_Status_t Pompe_Basculer(Pompe_Handle_t *hpompe);

// Change le mode de fonctionnement (AUTO ou MANUEL).
Pompe_Status_t Pompe_SetMode(Pompe_Handle_t *hpompe, Pompe_Mode_t mode);

// Configure les seuils bas et haut d'humidité pour la régulation avec hystérésis.
Pompe_Status_t Pompe_SetSeuils(Pompe_Handle_t *hpompe, float seuil_bas, float seuil_haut);

// Configure la régulation à partir d'une consigne centrale et d'une bande d'hystérésis.
Pompe_Status_t Pompe_SetConsigneHysteresis(Pompe_Handle_t *hpompe, float consigne, float hysteresis);

/* Met à jour la commande ON/OFF de la pompe selon la mesure d'humidité (mode AUTO).
 - Si le mode est MANUEL, la fonction ne modifie pas l'état de la pompe.
 - En mode AUTO :
        * humidite_pct <= seuil_bas  -> Pompe ON
        * humidite_pct >= seuil_haut -> Pompe OFF
        * entre les deux seuils      -> Maintien de l'état courant (hystérésis) */
Pompe_Status_t Pompe_RegulerHumidite(Pompe_Handle_t *hpompe, float humidite_pct);

// Retourne l'état courant de la pompe.
Pompe_Etat_t Pompe_GetEtat(const Pompe_Handle_t *hpompe);

// Retourne le mode courant de la pompe.
Pompe_Mode_t Pompe_GetMode(const Pompe_Handle_t *hpompe);

// Indique si la pompe est actuellement en fonctionnement.
bool Pompe_EstActive(const Pompe_Handle_t *hpompe);

#ifdef __cplusplus
}
#endif

#endif
