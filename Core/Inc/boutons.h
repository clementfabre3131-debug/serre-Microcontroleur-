#ifndef INC_BOUTONS_H_
#define INC_BOUTONS_H_

#include "stm32g0xx_hal.h"

/* Broches du Grove Dual Button */
#define PORT_BOUTON_AUTO    GPIOB
#define PIN_BOUTON_AUTO     GPIO_PIN_4   /* SIG1 */

#define PORT_BOUTON_MANUEL  GPIOB
#define PIN_BOUTON_MANUEL   GPIO_PIN_5   /* SIG2 */

/* Fonctions simples : retournent 1 si le bouton vient d'etre appuye, sinon 0 */
int bouton_auto_appuye(void);
int bouton_manuel_appuye(void);

#endif /* INC_BOUTONS_H_ */