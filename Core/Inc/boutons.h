#ifndef INC_BOUTONS_H_
#define INC_BOUTONS_H_

#include "stm32g0xx_hal.h"
#include <stdint.h>

/* Broches de la carte double bouton */
#define BTN_AUTO_PORT       GPIOB
#define BTN_AUTO_PIN        GPIO_PIN_0   /* D3 */

#define BTN_MANUEL_PORT     GPIOB
#define BTN_MANUEL_PIN      GPIO_PIN_1   /* D6 */

/* Etat logique lors de l'appui (RESET si Pull-Up, SET si Pull-Down) */
#define BTN_ETAT_APPUI      GPIO_PIN_RESET
#define BTN_DEBOUNCE_MS     50U

typedef enum {
    MODE_AUTO = 0,
    MODE_MANUEL
} Systeme_ModeTypeDef;

typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
    GPIO_PinState dernier_etat;
    uint32_t      dernier_temps_ms;
} Bouton_HandleTypeDef;

void Bouton_Init(Bouton_HandleTypeDef *hbtn, GPIO_TypeDef *port, uint16_t pin);
uint8_t Bouton_EstAppuye(Bouton_HandleTypeDef *hbtn);

#endif /* INC_BOUTONS_H_ */