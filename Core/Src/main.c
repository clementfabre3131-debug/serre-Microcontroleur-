/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Pilotage automatique et manuel (ventilateur et pompe)
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "pompe.h"
#include "humidite.h"
#include "temperature.h"
#include "ventilo.h"
#include "boutons.h"
#include <stdio.h>
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define PORT_POMPE       GPIOB
#define PIN_POMPE        GPIO_PIN_6
#define DELAI_MESURE_MS  1000
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
static Pompe_Handle_t hpompe;
static char message[96];
static uint32_t valeur_brute = 0;
static uint8_t humidite = 0;
Temp_HandleTypeDef    htemp;
Temp_DataTypeDef      temp_data;
Ventilo_HandleTypeDef hventilo;

int mode_manuel = 0;               /* 0 = mode auto, 1 = mode manuel */
int etat_ventilo_manuel = 0;       /* 0 = OFF, 1 = ON */
int etat_pompe_manuel = 0;         /* 0 = OFF, 1 = ON */
uint32_t temps_derniere_mesure = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_ADC1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void envoyer_texte(char *texte)
{
  HAL_UART_Transmit(&huart2, (uint8_t *)texte, strlen(texte), TEMP_UART_TIMEOUT_MS);
}

void tout_arreter(void)
{
  HAL_GPIO_WritePin(VENTILO_GPIO_PORT, VENTILO_GPIO_PIN, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(PORT_POMPE, PIN_POMPE, GPIO_PIN_RESET);
  hventilo.est_actif = 0;
  etat_ventilo_manuel = 0;
  etat_pompe_manuel = 0;
}

void afficher_menu_manuel(void)
{
  envoyer_texte("\r\n=== MODE MANUEL ===\r\n");
  envoyer_texte("Tapez 1 : Allumer / Eteindre le VENTILATEUR\r\n");
  envoyer_texte("Tapez 2 : Allumer / Eteindre la POMPE\r\n");
  envoyer_texte("Tapez 0 : Tout arreter\r\n");
  envoyer_texte("(Rappuyez sur le bouton MANUEL pour revenir en AUTO)\r\n> ");
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART2_UART_Init();
  MX_ADC1_Init();
  /* USER CODE BEGIN 2 */
  /* Initialisation de la pompe (mode AUTO par défaut, état OFF par sécurité) */
  Pompe_Init(&hpompe, GPIOB, GPIO_PIN_0, GPIOB, GPIO_PIN_1, NULL, 0);

  /* Seuils d'hystérésis : ON <= 35 %, OFF >= 50 % (à ajuster selon votre plante) */
  Pompe_SetSeuils(&hpompe, 35.0f, 50.0f);

  /* Calibration de l'ADC1 pour le capteur d'humidité */
  Humidite_Initialiser(&hadc1);
  if (Temp_Init(&htemp, &hadc1, ADC_CHANNEL_0, &huart2) != TEMP_OK)
  {
    Error_Handler();
  }

  Ventilo_Initialiser(&hventilo);
  tout_arreter();
  envoyer_texte("Demarrage en MODE AUTOMATIQUE\r\n");
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    /* 1. Mesure de l'humidité réelle du sol (%) */
    Humidite_Lire(&hadc1, &valeur_brute, &humidite);

    /* 2. Régulation automatique ON/OFF de la pompe avec hystérésis */
    Pompe_RegulerHumidite(&hpompe, (float)humidite);

    /* 3. Affichage de suivi en lecture seule sur le port série */
    int len = snprintf(message, sizeof(message),
                       "Brut: %lu | Humidite: %u%% | Pompe: %s\r\n",
                       (unsigned long)valeur_brute,
                       humidite,
                       Pompe_EstActive(&hpompe) ? "ON" : "OFF");
    if (len > 0) {
        HAL_UART_Transmit(&huart2, (uint8_t *)message, (uint16_t)len, 100);
    }

    HAL_Delay(1000);

    /* Bouton AUTO (PB4) : repasse en mode automatique */
    if (bouton_auto_appuye() == 1)
    {
      if (mode_manuel == 1)
      {
        tout_arreter();
        mode_manuel = 0;
        envoyer_texte("\r\n=== MODE AUTOMATIQUE ===\r\n");
      }
    }

    /* Bouton MANUEL (PB5) : entre ou sort du mode manuel */
    if (bouton_manuel_appuye() == 1)
    {
      if (mode_manuel == 0)
      {
        tout_arreter();
        mode_manuel = 1;
        afficher_menu_manuel();
      }
      else
      {
        tout_arreter();
        mode_manuel = 0;
        envoyer_texte("\r\n=== RETOUR EN MODE AUTOMATIQUE ===\r\n");
      }
    }

    /* Execution selon le mode actif */
    if (mode_manuel == 0)
    {
      /* Mode automatique : mesure toutes les 1000 ms sans bloquer les boutons */
      if ((HAL_GetTick() - temps_derniere_mesure) >= DELAI_MESURE_MS)
      {
        temps_derniere_mesure = HAL_GetTick();
        Temp_StatusTypeDef status = Temp_Read(&htemp, &temp_data);

        if (status == TEMP_OK)
        {
          uint8_t etat_ventilo = Ventilo_MettreAJour(&hventilo, temp_data.temperature_c);

          Temp_PrintTerminal(&htemp, &temp_data);

          char msg_ventilo[32];
          int len = snprintf(msg_ventilo, sizeof(msg_ventilo), "Ventilo : %s\r\n\r\n", etat_ventilo ? "ON" : "OFF");
          HAL_UART_Transmit(&huart2, (uint8_t *)msg_ventilo, (uint16_t)len, TEMP_UART_TIMEOUT_MS);
        }
        else if (status == TEMP_ERR_OUT_OF_RANGE)
        {
          Ventilo_MettreAJour(&hventilo, 0.0f);
          static const char warn_msg[] = "[WARN] Capteur TMP235 hors plage\r\n\r\n";
          HAL_UART_Transmit(&huart2, (uint8_t *)warn_msg, sizeof(warn_msg) - 1U, TEMP_UART_TIMEOUT_MS);
        }
        else
        {
          Ventilo_MettreAJour(&hventilo, 0.0f);
          static const char err_msg[] = "[ERR] Echec lecture ADC\r\n\r\n";
          HAL_UART_Transmit(&huart2, (uint8_t *)err_msg, sizeof(err_msg) - 1U, TEMP_UART_TIMEOUT_MS);
        }
      }
    }
    else
    {
      /* Mode manuel : 1 et 2 basculent ON/OFF, 0 coupe tout */
      char choix = 0;
      if (HAL_UART_Receive(&huart2, (uint8_t *)&choix, 1, 10) == HAL_OK)
      {
        if (choix == '1')
        {
          if (etat_ventilo_manuel == 0)
          {
            HAL_GPIO_WritePin(VENTILO_GPIO_PORT, VENTILO_GPIO_PIN, GPIO_PIN_SET);
            etat_ventilo_manuel = 1;
            envoyer_texte("Ventilateur : ON\r\n> ");
          }
          else
          {
            HAL_GPIO_WritePin(VENTILO_GPIO_PORT, VENTILO_GPIO_PIN, GPIO_PIN_RESET);
            etat_ventilo_manuel = 0;
            envoyer_texte("Ventilateur : OFF\r\n> ");
          }
        }
        else if (choix == '2')
        {
          if (etat_pompe_manuel == 0)
          {
            HAL_GPIO_WritePin(PORT_POMPE, PIN_POMPE, GPIO_PIN_SET);
            etat_pompe_manuel = 1;
            envoyer_texte("Pompe : ON\r\n> ");
          }
          else
          {
            HAL_GPIO_WritePin(PORT_POMPE, PIN_POMPE, GPIO_PIN_RESET);
            etat_pompe_manuel = 0;
            envoyer_texte("Pompe : OFF\r\n> ");
          }
        }
        else if (choix == '0')
        {
          tout_arreter();
          envoyer_texte("Tout est arrete\r\n> ");
        }
      }
    }
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSIDiv = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.LowPowerAutoPowerOff = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc1.Init.SamplingTimeCommon1 = ADC_SAMPLETIME_160CYCLES_5;
  hadc1.Init.SamplingTimeCommon2 = ADC_SAMPLETIME_160CYCLES_5;
  hadc1.Init.OversamplingMode = DISABLE;
  hadc1.Init.TriggerFrequencyMode = ADC_TRIGGER_FREQ_HIGH;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_4;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLINGTIME_COMMON_1;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_7, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_6|GPIO_PIN_7, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD3_GPIO_Port, LD3_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : T_NRST_Pin */
  GPIO_InitStruct.Pin = T_NRST_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(T_NRST_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : PB0 PB1 PB7 */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_7;
  /*Configure GPIO pins : PB0 PB1 PB6 PB7 */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_6|GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : LD3_Pin */
  GPIO_InitStruct.Pin = LD3_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD3_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : PB4 PB5 */
  GPIO_InitStruct.Pin = GPIO_PIN_4|GPIO_PIN_5;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */