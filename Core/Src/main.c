/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Serre intelligente - Mode Auto, Manuel et Reglage des seuils
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "temperature.h"
#include "ventilo.h"
#include "boutons.h"
#include "pompe.h"
#include "humidite.h"
#include <stdio.h>
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define CANAL_TEMP      ADC_CHANNEL_0   /* PA0 (A0) */
#define CANAL_HUMIDITE  ADC_CHANNEL_4   /* PA4 (A2) */
#define DELAI_MESURE    1000            /* 1000 ms = 1 seconde */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
Temp_HandleTypeDef    capteur_temp;
Temp_DataTypeDef      mesure_temp;
Ventilo_HandleTypeDef ventilateur;
Pompe_Handle_t        pompe;

int mode_manuel = 0;            /* 0 = Automatique, 1 = Manuel */
int mode_reglage_seuils = 0;    /* 0 = Menu manuel, 1 = Reglage des seuils */
int ventilo_manuel_allume = 0;  /* 0 = Eteint, 1 = Allume */

/* Seuils actifs utilises par le mode automatique */
int seuil_temp_auto = 23;       /* En degres C */
int seuil_hum_auto = 5;        /* En % (arret pompe a seuil + 15%) */

/* Seuils temporaires pendant le reglage (avant validation) */
int nouveau_seuil_temp = 23;
int nouveau_seuil_hum = 5;

uint32_t dernier_temps = 0;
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

/* Envoie un texte simple sur le terminal */
void envoyer_texte(char *texte)
{
  HAL_UART_Transmit(&huart2, (uint8_t *)texte, strlen(texte), 100);
}

/* Change le capteur lu par l'ADC (temperature ou humidite) */
void choisir_capteur_adc(uint32_t canal)
{
  ADC_ChannelConfTypeDef config = {0};

  hadc1.Instance->CHSELR = 0;
  config.Channel = canal;
  config.Rank = ADC_REGULAR_RANK_1;
  config.SamplingTime = ADC_SAMPLINGTIME_COMMON_1;
  HAL_ADC_ConfigChannel(&hadc1, &config);
}

/* Coupe le ventilateur et la pompe */
void tout_arreter(void)
{
  HAL_GPIO_WritePin(VENTILO_GPIO_PORT, VENTILO_GPIO_PIN, GPIO_PIN_RESET);
  ventilateur.est_actif = 0;
  ventilo_manuel_allume = 0;
  Pompe_Eteindre(&pompe);
}

/* Affiche les commandes du mode manuel */
void afficher_menu_manuel(void)
{
  char msg[80];

  envoyer_texte("\r\n MODE MANUEL \r\n");
  sprintf(msg, "Seuils AUTO actuels -> Temp : %d C | Humidite : %d%%\r\n", seuil_temp_auto, seuil_hum_auto);
  envoyer_texte(msg);
  envoyer_texte("1 : Allumer / Eteindre le VENTILATEUR\r\n");
  envoyer_texte("2 : Allumer / Eteindre la POMPE\r\n");
  envoyer_texte("3 : Regler les seuils du mode AUTO\r\n");
  envoyer_texte("0 : Tout arreter\r\n");
  envoyer_texte("(Rappuyez sur le bouton MANUEL pour revenir en AUTO)\r\n> ");
}

/* Affiche le sous-menu de reglage des seuils */
void afficher_menu_seuils(void)
{
  char msg[90];

  envoyer_texte("\r\n REGLAGE DES SEUILS \r\n");
  sprintf(msg, "Seuil Temperature : %d C   (a : +1 C | z : -1 C)\r\n", nouveau_seuil_temp);
  envoyer_texte(msg);
  sprintf(msg, "Seuil Humidite    : %d%%   (e : +5%% | r : -5%%)\r\n", nouveau_seuil_hum);
  envoyer_texte(msg);
  envoyer_texte("v : VALIDER les nouveaux seuils\r\n");
  envoyer_texte("q : ANNULER et revenir au menu manuel\r\n> ");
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

  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  MX_GPIO_Init();
  MX_USART2_UART_Init();
  MX_ADC1_Init();

  /* USER CODE BEGIN 2 */
  if (Temp_Init(&capteur_temp, &hadc1, CANAL_TEMP, &huart2) != TEMP_OK)
  {
    Error_Handler();
  }

  Humidite_Initialiser(&hadc1);
  Ventilo_Initialiser(&ventilateur);

  /* Initialisation de la pompe sur PB0 (IN1) et PB1 (IN2) */
  if (Pompe_Init(&pompe, GPIOB, GPIO_PIN_0, GPIOB, GPIO_PIN_1, NULL, 0) != POMPE_OK)
  {
    Error_Handler();
  }

  /* Applique les seuils de depart */
  Ventilo_ChangerSeuil(&ventilateur, (float)seuil_temp_auto);
  Pompe_SetSeuils(&pompe, (float)seuil_hum_auto, (float)(seuil_hum_auto + 15));

  tout_arreter();
  Pompe_SetMode(&pompe, POMPE_MODE_AUTO);
  envoyer_texte("Demarrage en MODE AUTOMATIQUE\r\n");
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    /* 1. Bouton AUTO (PB4) : force le retour en mode automatique */
    if (bouton_auto_appuye() == 1)
    {
      if (mode_manuel == 1)
      {
        tout_arreter();
        mode_manuel = 0;
        mode_reglage_seuils = 0;
        Pompe_SetMode(&pompe, POMPE_MODE_AUTO);
        envoyer_texte("\r\n=== MODE AUTOMATIQUE ===\r\n");
      }
    }

    /* 2. Bouton MANUEL (PB5) : active ou desactive le mode manuel */
    if (bouton_manuel_appuye() == 1)
    {
      if (mode_manuel == 0)
      {
        tout_arreter();
        mode_manuel = 1;
        mode_reglage_seuils = 0;
        Pompe_SetMode(&pompe, POMPE_MODE_MANUEL);
        afficher_menu_manuel();
      }
      else
      {
        tout_arreter();
        mode_manuel = 0;
        mode_reglage_seuils = 0;
        Pompe_SetMode(&pompe, POMPE_MODE_AUTO);
        envoyer_texte("\r\n=== RETOUR EN MODE AUTOMATIQUE ===\r\n");
      }
    }

    /* 3. Fonctionnement en MODE AUTOMATIQUE */
    if (mode_manuel == 0)
    {
      /* On fait une mesure toutes les 1000 ms (1 seconde) */
      if ((HAL_GetTick() - dernier_temps) >= DELAI_MESURE)
      {
        dernier_temps = HAL_GetTick();

        /* --- Lecture temperature et gestion ventilateur --- */
        choisir_capteur_adc(CANAL_TEMP);

        if (Temp_Read(&capteur_temp, &mesure_temp) == TEMP_OK)
        {
          int etat_ventilo = Ventilo_MettreAJour(&ventilateur, mesure_temp.temperature_c);
          Temp_PrintTerminal(&capteur_temp, &mesure_temp);

          if (etat_ventilo == 1)
          {
            envoyer_texte("Ventilo : ON\r\n");
          }
          else
          {
            envoyer_texte("Ventilo : OFF\r\n");
          }
        }
        else
        {
          Ventilo_MettreAJour(&ventilateur, 0.0f);
          envoyer_texte("Erreur capteur temperature\r\n");
        }

        /* --- Lecture humidite et gestion pompe --- */
        uint32_t valeur_brute = 0;
        uint8_t humidite_pct = 0;
        char message_hum[50];

        choisir_capteur_adc(CANAL_HUMIDITE);
        Humidite_Lire(&hadc1, &valeur_brute, &humidite_pct);
        Pompe_RegulerHumidite(&pompe, (float)humidite_pct);

        sprintf(message_hum, "Humidite : %d%%\r\n", humidite_pct);
        envoyer_texte(message_hum);

        if (Pompe_EstActive(&pompe) == true)
        {
          envoyer_texte("Pompe : ON\r\n\r\n");
        }
        else
        {
          envoyer_texte("Pompe : OFF\r\n\r\n");
        }
      }
    }
    /* 4. Fonctionnement en MODE MANUEL */
    else
    {
      char touche = 0;

      /* On regarde si l'utilisateur a tape une touche dans le terminal */
      if (HAL_UART_Receive(&huart2, (uint8_t *)&touche, 1, 10) == HAL_OK)
      {
        /* --- Sous-menu : REGLAGE DES SEUILS --- */
        if (mode_reglage_seuils == 1)
        {
          if (touche == 'a' || touche == 'A')
          {
            if (nouveau_seuil_temp < 50)
            {
              nouveau_seuil_temp = nouveau_seuil_temp + 1;
            }
            afficher_menu_seuils();
          }
          else if (touche == 'z' || touche == 'Z')
          {
            if (nouveau_seuil_temp > 5)
            {
              nouveau_seuil_temp = nouveau_seuil_temp - 1;
            }
            afficher_menu_seuils();
          }
          else if (touche == 'e' || touche == 'E')
          {
            if (nouveau_seuil_hum < 80)
            {
              nouveau_seuil_hum = nouveau_seuil_hum + 5;
            }
            afficher_menu_seuils();
          }
          else if (touche == 'r' || touche == 'R')
          {
            if (nouveau_seuil_hum > 5)
            {
              nouveau_seuil_hum = nouveau_seuil_hum - 5;
            }
            afficher_menu_seuils();
          }
          else if (touche == 'v' || touche == 'V')
          {
            /* Validation : on enregistre pour le mode AUTO, mais on reste en MANUEL */
            seuil_temp_auto = nouveau_seuil_temp;
            seuil_hum_auto = nouveau_seuil_hum;

            Ventilo_ChangerSeuil(&ventilateur, (float)seuil_temp_auto);
            Pompe_SetSeuils(&pompe, (float)seuil_hum_auto, (float)(seuil_hum_auto + 15));

            mode_reglage_seuils = 0;
            envoyer_texte("\r\n[OK] Nouveaux seuils enregistres pour le mode AUTO !\r\n");
            afficher_menu_manuel();
          }
          else if (touche == 'q' || touche == 'Q')
          {
            /* Annulation : on revient au menu manuel sans rien changer */
            mode_reglage_seuils = 0;
            envoyer_texte("\r\nReglage annule.\r\n");
            afficher_menu_manuel();
          }
        }
        /* --- Menu principal du MODE MANUEL --- */
        else
        {
          if (touche == '1')
          {
            if (ventilo_manuel_allume == 0)
            {
              HAL_GPIO_WritePin(VENTILO_GPIO_PORT, VENTILO_GPIO_PIN, GPIO_PIN_SET);
              ventilo_manuel_allume = 1;
              envoyer_texte("Ventilateur : ON\r\n> ");
            }
            else
            {
              HAL_GPIO_WritePin(VENTILO_GPIO_PORT, VENTILO_GPIO_PIN, GPIO_PIN_RESET);
              ventilo_manuel_allume = 0;
              envoyer_texte("Ventilateur : OFF\r\n> ");
            }
          }
          else if (touche == '2')
          {
            Pompe_Basculer(&pompe);

            if (Pompe_EstActive(&pompe) == true)
            {
              envoyer_texte("Pompe : ON\r\n> ");
            }
            else
            {
              envoyer_texte("Pompe : OFF\r\n> ");
            }
          }
          else if (touche == '3')
          {
            /* On copie les seuils actuels avant de modifier */
            nouveau_seuil_temp = seuil_temp_auto;
            nouveau_seuil_hum = seuil_hum_auto;
            mode_reglage_seuils = 1;
            afficher_menu_seuils();
          }
          else if (touche == '0')
          {
            tout_arreter();
            envoyer_texte("Tout est arrete\r\n> ");
          }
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

  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSIDiv = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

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

  sConfig.Channel = ADC_CHANNEL_0;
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

  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_6|GPIO_PIN_7, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(LD3_GPIO_Port, LD3_Pin, GPIO_PIN_RESET);

  GPIO_InitStruct.Pin = T_NRST_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(T_NRST_GPIO_Port, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_6|GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = LD3_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD3_GPIO_Port, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = GPIO_PIN_4|GPIO_PIN_5;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */