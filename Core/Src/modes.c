#include "modes.h"
#include "temperature.h"
#include "ventilo.h"
#include "boutons.h"
#include "pompe.h"
#include "humidite.h"
#include "LDR.h"
#include <stdio.h>
#include <string.h>

#define CANAL_TEMP      ADC_CHANNEL_0   // PA0 (A0)
#define CANAL_HUMIDITE  ADC_CHANNEL_4   // PA4 (A2)
#define DELAI_MESURE    1000            // 1000 ms (1 seconde)

// Périphériques STM32 reçus depuis main.c
static ADC_HandleTypeDef  *adc_serre;
static UART_HandleTypeDef *uart_serre;

// Handles des capteurs et actionneurs
static Temp_HandleTypeDef    capteur_temp;
static Temp_DataTypeDef      mesure_temp;
static Ventilo_HandleTypeDef ventilateur;
static Pompe_Handle_t        pompe;

// Variables d'état des modes
static int mode_manuel = 0;            // 0 : Auto, 1 : Manuel
static int mode_reglage_seuils = 0;    // 0 : Menu manuel, 1 : Réglage seuils
static int ventilo_manuel_allume = 0;  // 0 : Éteint, 1 : Allumé

// Seuils actifs du mode automatique
static int seuil_temp_auto = 23;
static int seuil_hum_auto = 5;
static int seuil_lum_auto = LDR_SEUIL_DEFAUT;

// Seuils temporaires pendant le réglage
static int nouveau_seuil_temp = 23;
static int nouveau_seuil_hum = 5;

static uint32_t dernier_temps = 0;

// Fonctions internes

// Envoie du texte sur le terminal série
static void envoyer_texte(char *texte)
{
    HAL_UART_Transmit(uart_serre, (uint8_t *)texte, strlen(texte), 100);
}

// Sélectionne un canal unique sur l'ADC1
static void choisir_capteur_adc(uint32_t canal)
{
    ADC_ChannelConfTypeDef config = {0};

    adc_serre->Instance->CHSELR = 0;
    config.Channel = canal;
    config.Rank = ADC_REGULAR_RANK_1;
    config.SamplingTime = ADC_SAMPLINGTIME_COMMON_1;
    HAL_ADC_ConfigChannel(adc_serre, &config);
}

// Arrête tous les actionneurs par sécurité
static void tout_arreter(void)
{
    HAL_GPIO_WritePin(VENTILO_GPIO_PORT, VENTILO_GPIO_PIN, GPIO_PIN_RESET);
    ventilateur.est_actif = 0;
    ventilo_manuel_allume = 0;
    Pompe_Eteindre(&pompe);
    LDR_EteindreLED();
}

// Affiche le menu du mode manuel
static void afficher_menu_manuel(void)
{
    char msg[80];

    envoyer_texte("\r\n MODE MANUEL \r\n");
    sprintf(msg, "Seuils AUTO -> Temp : %d C | Hum : %d%% | Lum : %d%%\r\n",
            seuil_temp_auto, seuil_hum_auto, seuil_lum_auto);
    envoyer_texte(msg);
    envoyer_texte("1 : Allumer / Eteindre le VENTILATEUR\r\n");
    envoyer_texte("2 : Allumer / Eteindre la POMPE\r\n");
    envoyer_texte("3 : Allumer / Eteindre la LED\r\n");
    envoyer_texte("4 : Regler les seuils du mode AUTO\r\n");
    envoyer_texte("0 : Tout arreter\r\n");
    envoyer_texte("(Appuyez sur le bouton AUTO pour revenir en AUTO)\r\n> ");
}

// Affiche le sous-menu de réglage des seuils
static void afficher_menu_seuils(void)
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

// Lit les capteurs et régule les actionneurs toutes les secondes
static void executer_mode_auto(void)
{
    if ((HAL_GetTick() - dernier_temps) < DELAI_MESURE)
    {
        return;
    }
    dernier_temps = HAL_GetTick();

    // 1. Température + Ventilateur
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

    // 2. Humidité + Pompe
    uint32_t valeur_brute = 0;
    uint8_t humidite_pct = 0;
    char message_hum[50];

    choisir_capteur_adc(CANAL_HUMIDITE);
    Humidite_Lire(adc_serre, &valeur_brute, &humidite_pct);
    Pompe_RegulerHumidite(&pompe, (float)humidite_pct);

    sprintf(message_hum, "Humidite : %d%%\r\n", humidite_pct);
    envoyer_texte(message_hum);

    if (Pompe_EstActive(&pompe) == true)
    {
        envoyer_texte("Pompe : ON\r\n");
    }
    else
    {
        envoyer_texte("Pompe : OFF\r\n");
    }

    // 3. Lumière (LDR) + LED
    char message_lum[50];

    choisir_capteur_adc(LDR_CANAL_ADC);
    int lumiere_pct = LDR_LirePourcentage(adc_serre);
    LDR_RegulerAuto(lumiere_pct, seuil_lum_auto);

    sprintf(message_lum, "Lumiere : %d%%\r\n", lumiere_pct);
    envoyer_texte(message_lum);

    if (LDR_EstLEDAllumee() == 1)
    {
        envoyer_texte("LED : ON\r\n\r\n");
    }
    else
    {
        envoyer_texte("LED : OFF\r\n\r\n");
    }
}

// Gère les commandes clavier reçues en UART
static void executer_mode_manuel(void)
{
    char touche = 0;

    if (HAL_UART_Receive(uart_serre, (uint8_t *)&touche, 1, 10) != HAL_OK)
    {
        return;
    }

    // Sous-menu réglage des seuils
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
        // Valide et applique les nouveaux seuils
        else if (touche == 'v' || touche == 'V')
        {
            seuil_temp_auto = nouveau_seuil_temp;
            seuil_hum_auto = nouveau_seuil_hum;
            Ventilo_ChangerSeuil(&ventilateur, (float)seuil_temp_auto);
            Pompe_SetSeuils(&pompe, (float)seuil_hum_auto, (float)(seuil_hum_auto + 10));

            mode_reglage_seuils = 0;
            envoyer_texte("\r\n[OK] Nouveaux seuils enregistres pour le mode AUTO !\r\n");
            afficher_menu_manuel();
        }
        // Annule le réglage
        else if (touche == 'q' || touche == 'Q')
        {
            mode_reglage_seuils = 0;
            envoyer_texte("\r\nReglage annule.\r\n");
            afficher_menu_manuel();
        }
    }
    // Menu principal manuel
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
            LDR_BasculerLED();
            if (LDR_EstLEDAllumee() == 1)
            {
                envoyer_texte("LED : ON\r\n> ");
            }
            else
            {
                envoyer_texte("LED : OFF\r\n> ");
            }
        }
        else if (touche == '4')
        {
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

// Fonctions publiques

// Initialise les modules et démarre en mode AUTO
int Modes_Initialiser(ADC_HandleTypeDef *hadc, UART_HandleTypeDef *huart)
{
    adc_serre = hadc;
    uart_serre = huart;

    if (Temp_Init(&capteur_temp, adc_serre, CANAL_TEMP, uart_serre) != TEMP_OK)
    {
        return -1;
    }

    Humidite_Initialiser(adc_serre);
    Ventilo_Initialiser(&ventilateur);
    LDR_Initialiser();

    if (Pompe_Init(&pompe, GPIOB, GPIO_PIN_0, GPIOB, GPIO_PIN_1, NULL, 0) != POMPE_OK)
    {
        return -1;
    }

    Ventilo_ChangerSeuil(&ventilateur, (float)seuil_temp_auto);
    Pompe_SetSeuils(&pompe, (float)seuil_hum_auto, (float)(seuil_hum_auto + 10));

    tout_arreter();
    mode_manuel = 0;
    mode_reglage_seuils = 0;
    Pompe_SetMode(&pompe, POMPE_MODE_AUTO);
    envoyer_texte("Demarrage en MODE AUTOMATIQUE\r\n");

    return 0;
}

// Gère les boutons AUTO/MANUEL et exécute le mode actif
void Modes_MettreAJour(void)
{
    // 1. Bouton AUTO (PB4) : passe en mode automatique
    if (bouton_auto_appuye() == 1)
    {
        if (mode_manuel == 1)
        {
            tout_arreter();
            mode_manuel = 0;
            mode_reglage_seuils = 0;
            Pompe_SetMode(&pompe, POMPE_MODE_AUTO);
            envoyer_texte("\r\n MODE AUTOMATIQUE \r\n");
        }
    }

    // 2. Bouton MANUEL (PB5) : passe uniquement en mode manuel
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
    }

    // 3. Exécution du mode actif
    if (mode_manuel == 0)
    {
        executer_mode_auto();
    }
    else
    {
        executer_mode_manuel();
    }
}