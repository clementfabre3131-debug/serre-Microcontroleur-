Serre Intelligente — STM32G031K8

Système embarqué de surveillance et de régulation automatique d'une mini-serre basé sur un microcontrôleur STM32G031K8 (Nucleo-32) programmé en C avec la bibliothèque STM32 HAL.

Fonctionnalités

  Acquisition capteurs (ADC1 12 bits) :
    Mesure de la température ambiante (capteur analogique linéaire TMP235).
    Mesure de l'humidité du sol (sonde capacitive Seeed Studio 101020614).
    Mesure de la luminosité ambiante (photorésistance LDR en pont diviseur avec résistance de 13 kΩ).

  Régulation automatique avec hystérésis :
    Pilotage du ventilateur pour réguler la température.
    Pilotage de la pompe à eau pour maintenir l'humidité du sol.
    Pilotage d'un éclairage d'appoint (LED) lorsque la luminosité est insuffisante.

  
