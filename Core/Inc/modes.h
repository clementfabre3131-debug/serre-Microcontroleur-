#ifndef INC_MODES_H_
#define INC_MODES_H_

#include "stm32g0xx_hal.h"

/* Initialise tous les capteurs, actionneurs et demarre en mode AUTO.
   Retourne 0 si tout est OK, -1 en cas d'erreur. */
int Modes_Initialiser(ADC_HandleTypeDef *hadc, UART_HandleTypeDef *huart);

/* A appeler en boucle dans while(1) : gere les boutons, le mode AUTO et le mode MANUEL */
void Modes_MettreAJour(void);

#endif /* INC_MODES_H_ */