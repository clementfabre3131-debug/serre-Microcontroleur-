Serre Intelligente — STM32G031K8

Système embarqué de surveillance et de régulation automatique d'une mini-serre basé sur un microcontrôleur STM32G031K8 (Nucleo-32) programmé en C avec la bibliothèque STM32 HAL.

Réalisé par : FABRE Clément, KUTCHUKIAN Mathieu, JEUNET Tristan

CESI FISA30 S3E
______________________________________________________________________________________________________________________


Fonctionnalités :
-----------------

Acquisition des capteurs (ADC1 — 12 bits) :
    Les mesures passent par le périphérique ADC1 configuré en 12 bits (4 096 niveaux, de 0 à 4 095).

    - Température ambiante (TMP235) : capteur analogique linéaire de 10 mV/°C avec un offset de 500 mV à 0 °C. Conversion directe depuis la tension mesurée : T (°C) = (V_mesurée [mV] - 500) / 10.

    - Humidité du sol (Seeed Studio 101020614) : sonde capacitive sans contact électrique direct avec l'eau, ce qui limite la corrosion par électrolyse. La tension lue est convertie en pourcentage par étalonnage (sol sec / sol humide).

    - Luminosité ambiante (LDR) : photorésistance en pont diviseur avec une résistance fixe de 13 kΩ. Sa résistance diminue quand l'éclairement augmente, faisant varier la tension sur l'entrée ADC.



Régulation automatique avec hystérésis :
    Chaque boucle utilise deux seuils (activation et arrêt) pour éviter les commutations répétées autour d'une valeur limite. Le ventilateur et la pompe sont pilotés via un étage de puissance externe (motodriver-2) pour ne pas solliciter directement les broches GPIO.

    - Ventilateur (température) : activation au-dessus du seuil haut, arrêt sous le seuil bas.

    - Pompe à eau (humidité du sol) : activation sous le seuil bas, arrêt au-dessus du seuil haut.

    - Éclairage d'appoint (LED) : allumage sous le seuil bas de luminosité, extinction au-dessus du seuil haut.

  

