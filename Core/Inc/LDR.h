#ifndef INC_LDR_H_
#define INC_LDR_H_

#include "stm32g0xx_hal.h"

/* Broches et parametres par defaut */
#define LDR_CANAL_ADC       ADC_CHANNEL_1   /* PA1 (A1) */
#define LDR_LED_PORT        GPIOA           /* LED externe sur D9 (PA8) */
#define LDR_LED_PIN         GPIO_PIN_8

#define LDR_SEUIL_DEFAUT    70              /* Allume la LED en dessous de 30% */
#define LDR_HYSTERESIS      10              /* Eteint la LED au-dessus de seuil + 10% */

void LDR_Initialiser(void);
int  LDR_LirePourcentage(ADC_HandleTypeDef *hadc);
void LDR_RegulerAuto(int lumiere_pct, int seuil);
void LDR_AllumerLED(void);
void LDR_EteindreLED(void);
void LDR_BasculerLED(void);
int  LDR_EstLEDAllumee(void);

#endif /* INC_LDR_H_ */