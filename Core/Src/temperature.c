#include "temperature.h"
#include <stdio.h>

// Constantes du modèle linéaire par morceaux du TMP235 (Datasheet TI SBOS857E, Table 1)
#define TMP235_SEG1_VMAX_MV     1500.0f   // -40°C à +100°C
#define TMP235_SEG1_VOFFS_MV    500.0f
#define TMP235_SEG1_TC_MV_C     10.0f
#define TMP235_SEG1_TINFL_C     0.0f

#define TMP235_SEG2_VMAX_MV     1752.5f   // +100°C à +125°C
#define TMP235_SEG2_VOFFS_MV    1500.0f
#define TMP235_SEG2_TC_MV_C     10.1f
#define TMP235_SEG2_TINFL_C     100.0f

#define TMP235_SEG3_VOFFS_MV    1752.5f   // +125°C à +150°C
#define TMP235_SEG3_TC_MV_C     10.6f
#define TMP235_SEG3_TINFL_C     125.0f

// Sélectionne le canal ADC avant acquisition
static Temp_StatusTypeDef Temp_SelectChannel(Temp_HandleTypeDef *htemp)
{
    ADC_ChannelConfTypeDef sConfig = {0};

    sConfig.Channel      = htemp->adc_channel;
    sConfig.SamplingTime = ADC_SAMPLINGTIME_COMMON_1;

    // Adapte les paramètres selon le mode du séquenceur ADC
    if ((htemp->hadc->Instance->CFGR1 & ADC_CFGR1_CHSELRMOD) != 0U) {
        sConfig.Rank = ADC_REGULAR_RANK_1;
    } else {
        sConfig.Rank = ADC_RANK_CHANNEL_NUMBER;
    }

    if (HAL_ADC_ConfigChannel(htemp->hadc, &sConfig) != HAL_OK) {
        return TEMP_ERR_ADC;
    }

    return TEMP_OK;
}

// Initialise le handle,calibre l'ADC et sélectionne le canal
Temp_StatusTypeDef Temp_Init(Temp_HandleTypeDef *htemp,
                             ADC_HandleTypeDef *hadc,
                             uint32_t adc_channel,
                             UART_HandleTypeDef *huart)
{
    if ((htemp == NULL) || (hadc == NULL)) {
        return TEMP_ERR_PARAM;
    }

    htemp->hadc        = hadc;
    htemp->adc_channel = adc_channel;
    htemp->huart       = huart;
    htemp->vref_mv     = TEMP_DEFAULT_VREF_MV;
    htemp->nb_samples  = TEMP_DEFAULT_NB_SAMPLES;
    htemp->cal_gain     = 1.0f;
    htemp->cal_offset_c = 0.0f;

    // Calibration matérielle de l'ADC
    if (HAL_ADCEx_Calibration_Start(htemp->hadc) != HAL_OK) {
        return TEMP_ERR_ADC;
    }

    return Temp_SelectChannel(htemp);
}

// Met à jour la tension de référence VREF utilisée pour la conversion ADC -> mV
Temp_StatusTypeDef Temp_SetVref(Temp_HandleTypeDef *htemp, float vref_mv)
{
    if ((htemp == NULL) || (vref_mv < 1800.0f) || (vref_mv > 3600.0f)) {
        return TEMP_ERR_PARAM;
    }

    htemp->vref_mv = vref_mv;
    return TEMP_OK;
}

// Définit une correction affine (gain et offset en °C) appliquée après conversion
Temp_StatusTypeDef Temp_SetCalibration(Temp_HandleTypeDef *htemp,
                                       float gain,
                                       float offset_c)
{
    if ((htemp == NULL) || (gain <= 0.0f)) {
        return TEMP_ERR_PARAM;
    }

    htemp->cal_gain     = gain;
    htemp->cal_offset_c = offset_c;
    return TEMP_OK;
}


// Convertit la tension (mV) en °C selon les 3 plages linéaires du TMP235
float Temp_ConvertMvToCelsius(float voltage_mv)
{
    // Equation : TA = (VOUT - VOFFS) / TC + TINFL
    if (voltage_mv < TMP235_SEG1_VMAX_MV) {
        return ((voltage_mv - TMP235_SEG1_VOFFS_MV) / TMP235_SEG1_TC_MV_C) + TMP235_SEG1_TINFL_C;
    } else if (voltage_mv <= TMP235_SEG2_VMAX_MV) {
        return ((voltage_mv - TMP235_SEG2_VOFFS_MV) / TMP235_SEG2_TC_MV_C) + TMP235_SEG2_TINFL_C;
    } else {
        return ((voltage_mv - TMP235_SEG3_VOFFS_MV) / TMP235_SEG3_TC_MV_C) + TMP235_SEG3_TINFL_C;
    }
}

// Effectue une acquisition moyennée, convertit en °C et applique la calibration
Temp_StatusTypeDef Temp_Read(Temp_HandleTypeDef *htemp, Temp_DataTypeDef *data)
{
    if ((htemp == NULL) || (htemp->hadc == NULL) || (data == NULL)) {
        return TEMP_ERR_PARAM;
    }

    uint16_t samples = (htemp->nb_samples > 0U) ? htemp->nb_samples : 1U;
    uint32_t adc_sum = 0U;

    // Resélectionne le canal au cas où l'ADC est partagé avec d'autres capteurs
    if (Temp_SelectChannel(htemp) != TEMP_OK) {
        return TEMP_ERR_ADC;
    }

    // Accumulation de plusieurs échantillons pour lisser le bruit par moyennage
    for (uint16_t i = 0U; i < samples; i++) {
        if (HAL_ADC_Start(htemp->hadc) != HAL_OK) {
            return TEMP_ERR_ADC;
        }

        if (HAL_ADC_PollForConversion(htemp->hadc, TEMP_ADC_TIMEOUT_MS) != HAL_OK) {
            // Arrêt propre de l'ADC en cas d'échec ou de timeout
            (void)HAL_ADC_Stop(htemp->hadc);
            return TEMP_ERR_ADC;
        }

        adc_sum += HAL_ADC_GetValue(htemp->hadc);

        if (HAL_ADC_Stop(htemp->hadc) != HAL_OK) {
            return TEMP_ERR_ADC;
        }
    }

    // Calcul de la moyenne brute, conversion en mV puis en °C calibré
    data->raw_adc       = (uint16_t)(adc_sum / samples);
    data->voltage_mv    = ((float)data->raw_adc * htemp->vref_mv) / TEMP_ADC_MAX_VALUE;
    float raw_temp_c    = Temp_ConvertMvToCelsius(data->voltage_mv);
    data->temperature_c = (raw_temp_c * htemp->cal_gain) + htemp->cal_offset_c;

    // Vérification matérielle (capteur débranché ou court-circuité)
    if ((data->voltage_mv < TEMP_TMP235_VMIN_MV) || (data->voltage_mv > TEMP_TMP235_VMAX_MV)) {
        return TEMP_ERR_OUT_OF_RANGE;
    }

    return TEMP_OK;
}

// Formate et transmet la mesure sur l'UART sans utiliser le format %f dans snprintf
Temp_StatusTypeDef Temp_PrintTerminal(Temp_HandleTypeDef *htemp,
                                      const Temp_DataTypeDef *data)
{
    if ((htemp == NULL) || (htemp->huart == NULL) || (data == NULL)) {
        return TEMP_ERR_PARAM;
    }

    // Conversion en centièmes de °C et en mV 
    // Arrondi à l'entier le plus proche (+0.5 / -0.5) et séparation partie entière / décimale
    int32_t temp_x100 = (int32_t)(data->temperature_c * 100.0f
                        + ((data->temperature_c >= 0.0f) ? 0.5f : -0.5f));
    const char *sign  = (temp_x100 < 0) ? "-" : "";
    int32_t abs_x100  = (temp_x100 < 0) ? -temp_x100 : temp_x100;
    int32_t int_part  = abs_x100 / 100;
    int32_t frac_part = abs_x100 % 100;

    int32_t mv_int = (int32_t)(data->voltage_mv + 0.5f);

    char tx_buf[80];
    int len = snprintf(tx_buf, sizeof(tx_buf),
                       "Temp: %s%ld.%02ld C | Vout: %ld mV | ADC: %u\r\n",
                       sign, (long)int_part, (long)frac_part,
                       (long)mv_int, data->raw_adc);

    // Vérifie l'absence d'erreur de formatage ou de troncature du tampon
    if ((len <= 0) || (len >= (int)sizeof(tx_buf))) {
        return TEMP_ERR_UART;
    }

    if (HAL_UART_Transmit(htemp->huart, (uint8_t *)tx_buf, (uint16_t)len, TEMP_UART_TIMEOUT_MS) != HAL_OK) {
        return TEMP_ERR_UART;
    }

    return TEMP_OK;
}