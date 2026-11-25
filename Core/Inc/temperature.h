#ifndef TEMPERATURE_H
#define TEMPERATURE_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32g0xx_hal.h"
#include <stdint.h>

// Paramètres ADC (NUCLEO-G031K8 : VDDA = 3.3V, ADC 12 bits)
#define TEMP_DEFAULT_VREF_MV        3300.0f
#define TEMP_ADC_MAX_VALUE          4095.0f
#define TEMP_DEFAULT_NB_SAMPLES     16U
#define TEMP_ADC_TIMEOUT_MS         100U
#define TEMP_UART_TIMEOUT_MS        100U

// Plage de tension valide du TMP235 (-40°C -> 100 mV ; +150°C -> 2017.5 mV)
#define TEMP_TMP235_VMIN_MV         50.0f
#define TEMP_TMP235_VMAX_MV         2100.0f


typedef enum {
    TEMP_OK = 0,
    TEMP_ERR_PARAM,
    TEMP_ERR_ADC,
    TEMP_ERR_UART,
    TEMP_ERR_OUT_OF_RANGE
} Temp_StatusTypeDef;


// Configuration de l'état du capteur
typedef struct {
    ADC_HandleTypeDef  *hadc;         /**< Pointeur vers le handle ADC (ex: &hadc1) */
    uint32_t            adc_channel;  /**< Canal ADC (ex: ADC_CHANNEL_0) */
    UART_HandleTypeDef *huart;        /**< Pointeur vers le handle UART terminal (ex: &huart2) */
    float               vref_mv;      /**< Tension de référence ADC réelle en mV */
    uint16_t            nb_samples;   /**< Nombre d'échantillons pour le moyennage */
    float               cal_gain;     /**< Coefficient de pente (1.0f par défaut) */
    float               cal_offset_c; /**< Décalage d'étalonnage en °C (0.0f par défaut) */
} Temp_HandleTypeDef;

Temp_StatusTypeDef Temp_SetVref(Temp_HandleTypeDef *htemp, float vref_mv);
Temp_StatusTypeDef Temp_SetCalibration(Temp_HandleTypeDef *htemp,
                                       float gain,
                                       float offset_c);


// Résultats d'une acquisition de température
typedef struct {
    uint16_t raw_adc;        // <-- Valeur numérique brute moyennée (0..4095)
    float    voltage_mv;     // <-- Tension mesurée en mV
    float    temperature_c;  // <-- Température calculée en °C
} Temp_DataTypeDef;

// Initialise le handle température et calibre l'ADC interne du STM32G0.
Temp_StatusTypeDef Temp_Init(Temp_HandleTypeDef *htemp,
                             ADC_HandleTypeDef *hadc,
                             uint32_t adc_channel,
                             UART_HandleTypeDef *huart);

// Convertit une tension (mV) en température (°C) selon le modèle
float Temp_ConvertMvToCelsius(float voltage_mv);

// Réalise une acquisition moyennée sur l'ADC et calcule la température.
Temp_StatusTypeDef Temp_Read(Temp_HandleTypeDef *htemp, Temp_DataTypeDef *data);

// Affiche la température, la tension et la valeur brute sur le terminal UART.
Temp_StatusTypeDef Temp_PrintTerminal(Temp_HandleTypeDef *htemp,
                                      const Temp_DataTypeDef *data);

#ifdef __cplusplus
}
#endif

#endif