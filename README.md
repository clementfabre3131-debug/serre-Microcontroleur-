Serre Intelligente — STM32G031K8

Système embarqué de surveillance et de régulation automatique d'une mini-serre basé sur un microcontrôleur STM32G031K8 (Nucleo-32) programmé en C avec la bibliothèque STM32 HAL.

Réalisé par : FABRE Clément, KUTCHUKIAN Mathieu, JEUNET Tristan

CESI FISA30 S3E


Fonctionnalités :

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

  
Brochage
Capteurs (entrées ADC1)

PA0 (A0) : Capteur de température (TMP235)

PA1 (A1) : Capteur de luminosité (LDR + résistance 13 kΩ)

PA4 (A2) : Capteur d'humidité du sol (sonde capacitive)

Actionneurs (sorties GPIO)

PB7 : Ventilateur (via motodriver-2)

PB0 / PB1 : Pompe à eau (via pont en H)

PA8 (D9) : LED d'éclairage d'appoint

Commandes et communication

PB4 : Bouton AUTO (pull-up interne)

PB5 : Bouton MANUEL (pull-up interne)

PA2 : Liaison série UART2 TX (ST-Link)


Utilisation :

Configuration du terminal série :
    Vitesse : 115 200 bauds
    Format : 8 bits de données, pas de parité, 1 bit de stop (8N1)

Modes de fonctionnement :
    Mode Automatique (par défaut au démarrage ou via le bouton AUTO) : lecture des capteurs et régulation des actionneurs toutes les secondes avec affichage sur le terminal.
Mode Manuel (via le bouton MANUEL - PB5) : arrête les actionneurs par sécurité et affiche le menu suivant dans le terminal :
    1 : Allumer / Éteindre le ventilateur
    2 : Allumer / Éteindre la pompe
    3 : Allumer / Éteindre la LED
    4 : Régler les seuils du mode automatique (touches a/z pour température, e/r pour humidité, v pour valider, q pour annuler)
    0 : Tout arrêter


Architecture du code :

    main.c : initialisation matérielle (horloge, GPIO, ADC1, USART2) et boucle principale.
    modes.c / .h : machine à états (AUTO / MANUEL), gestion des boutons, menu UART et partage des canaux ADC.
    humidite.c / .h : calibration de l'ADC, acquisition et conversion en pourcentage (0 % sec à 100 % humide).
    ventilo.c / .h : pilotage du ventilateur et régulation à hystérésis selon la température.
    pompe.c / .h : pilotage du pont en H et régulation à hystérésis selon l'humidité du sol.
    LDR.c / .h : lecture de la luminosité et régulation automatique de la LED d'éclairage.