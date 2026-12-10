#ifndef INC_VENTILO_H_
#define INC_VENTILO_H_

#include "stm32g0xx_hal.h"
#include <stdint.h>

/* Broche de commande Input 3 du SBC-MotoDriver2 (D4 = PB7) */
#define VENTILO_GPIO_PORT       GPIOB
#define VENTILO_GPIO_PIN        GPIO_PIN_7

/* Seuil d'activation (23.0°C) et hystérésis */
#define VENTILO_SEUIL_ON_C      23.0f
#define VENTILO_HYSTERESIS_C    0.5f

typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
    float         seuil_on_c;
    float         hysteresis_c;
    uint8_t       est_actif;
} Ventilo_HandleTypeDef;

void Ventilo_Initialiser(Ventilo_HandleTypeDef *hventilo);
void Ventilo_ChangerSeuil(Ventilo_HandleTypeDef *hventilo, float nouveau_seuil_c);
uint8_t Ventilo_MettreAJour(Ventilo_HandleTypeDef *hventilo, float temperature_c);

#endif /* INC_VENTILO_H_ */