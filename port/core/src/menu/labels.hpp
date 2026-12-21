#pragma once
#include <string_view>

namespace rd::menu_data {
// MenuConfigurationData label and value coordinates relative to (160, 100).
// Retain the game's font encoding for localized glyphs.
struct Label {
    int x, y;
    std::string_view text;
    int value_x = 0;
    std::string_view choices{};
};
struct PageLabels {
    int page;
    Label rows[8];
};
inline constexpr PageLabels labels[6][11] = {
    {
        {0, {
            {-20, 15, "YES"},
            {-20, 34, "NO"},
        }},
        {7, {
            {-127, -74, "TURN LEFT"},
            {-127, -55, "TURN RIGHT"},
            {-127, -36, "ACC."},
            {-127, -17, "BRAKE"},
            {-127, 2, "GEAR UP"},
            {-127, 21, "GEAR DOWN"},
            {-127, 40, "BOOST"},
            {-127, 59, "REAR VIEW"},
        }},
        {9, {
            {-109, -28, "DIFFICULTY", 36, "NOVICE|AMATEUR|PRO|MIRROR"},
            {-109, -9, "GHOST CAR", 36, "OFF|ON"},
            {-109, 10, "OBSTACLES", 36, "OFF|ON"},
        }},
        {10, {
            {-131, -28, "RESOLUTION", 28, "320X200|640X480|800X600"},
            {-131, -9, "SCREEN SIZE", 28, "TINY|SMALL|MEDIUM|FULL"},
            {-131, 10, "MIP MAPPING", 28, "OFF|ON"},
            {-131, 29, "PERSP. POLY", 28, "OFF|ON"},
            {-131, 48, "SKID MARKS", 28, "OFF|ON"},
            {-131, 67, "SMOKE", 28, "OFF|ON"},
        }},
        {11, {
            {-117, -28, "CD MUSIC", 35, "OFF|ON"},
            {-117, -9, "SFX VOLUME", 35, "0|1|2|3|4|5|6|7|8|9|10"},
            {-117, 10, "CD TRACK", 35, "RANDOM|DEFAULT|1|2|3|4|5|6|7"},
        }},
        {12, {
            {-121, -36, "NAME"},
            {-121, -17, "GEARBOX", 14, "MANUAL|AUTO"},
            {-121, 2, "CONTROLS", 14, "KEYBOARD|JOYSTICK|PEDALS|JOYPAD"},
            {-121, 21, "AUTO ACC", 14, "OFF|ON"},
            {-121, 40, "KEYBOARD CONFIG"},
            {-121, 59, "JOYSTICK CALIB"},
            {-121, 78, "PEDALS CALIB"},
        }},
        {18, {
            {-74, -28, "CHAMPIONSHIP"},
            {-74, -9, "SINGLE RACE"},
            {-74, 10, "TIME TRIAL"},
            {-74, 29, "PURSUE MODE"},
        }},
        {20, {
            {-76, -28, "SPLITSCREEN"},
            {-76, -9, "NETWORK GAME"},
        }},
        {21, {
            {-133, -67, "TRACK"},
            {-133, -48, "TIME", -40, "TOTAL|LAP"},
        }},
        {22, {
            {-93, -36, "GAME OPTIONS"},
            {-93, -17, "GFX OPTIONS"},
            {-93, 2, "SOUND OPTIONS"},
            {-93, 21, "PLAYER 1 OPTIONS"},
            {-93, 40, "PLAYER 2 OPTIONS"},
            {-93, 59, "RESTORE SETTINGS"},
            {-93, 78, "RESET GHOST CAR"},
        }},
        {23, {
            {-77, -28, "SINGLE PLAYER"},
            {-77, -9, "MULTI PLAYER"},
            {-77, 10, "OPTIONS"},
            {-77, 29, "BEST TIMES"},
            {-77, 48, "QUIT"},
        }},
    },
    {
        {0, {
            {-20, 15, "JA"},
            {-20, 34, "NEIN"},
        }},
        {7, {
            {-138, -74, "LINKS"},
            {-138, -55, "RECHTS"},
            {-138, -36, "GAS"},
            {-138, -17, "BREMSE"},
            {-138, 2, "GANG RAUF"},
            {-138, 21, "GANG RUNTER"},
            {-138, 40, "BOOST"},
            {-138, 59, "HECKANSICHT"},
        }},
        {9, {
            {-136, -28, "STUFE", 20, "ANFbNGER|AMATEUR|PROFI|GESPIEGELT"},
            {-136, -9, "GEIST", 20, "AUS|AN"},
            {-136, 10, "HINDERNISSE", 20, "AUS|AN"},
        }},
        {10, {
            {-137, -28, "BILDMODUS", 34, "320X200|640X480|800X600"},
            {-137, -9, "BILDGRcSSE", 34, "WINZIG|KLEIN|MITTEL|VOLLBILD"},
            {-137, 10, "MIP-MAPPING", 34, "AUS|AN"},
            {-137, 29, "PERSP.KORR.", 34, "AUS|AN"},
            {-137, 48, "BREMSSPUREN", 34, "AUS|AN"},
            {-137, 67, "RAUCH", 34, "AUS|AN"},
        }},
        {11, {
            {-132, -28, "CD-MUSIK", 32, "AUS|AN"},
            {-132, -9, "SFX-LAUTST.", 32, "0|1|2|3|4|5|6|7|8|9|10"},
            {-132, 10, "CD TITEL", 32, "ZUFbLLIG|STANDARD|1|2|3|4|5|6|7"},
        }},
        {12, {
            {-127, -36, "NAME"},
            {-127, -17, "SCHALTUNG", 20, "MANUELL|AUTOMATIK"},
            {-127, 2, "STEUERUNG", 20, "TASTATUR|JOYSTICK|PEDALE|JOYPAD"},
            {-127, 21, "DAUERGAS", 20, "AUS|AN"},
            {-127, 40, "TASTATURBELEGUNG"},
            {-127, 59, "STICK-KALIBRIERUNG"},
            {-127, 78, "PEDAL-KALIBRIERUNG"},
        }},
        {18, {
            {-74, -28, "MEISTERSCHAFT"},
            {-74, -9, "EINZELRENNEN"},
            {-74, 10, "ZEITRENNEN"},
            {-74, 29, "VERFOLGERMODUS"},
        }},
        {20, {
            {-76, -28, "SPLIT-SCREEN"},
            {-76, -9, "NETZWERKSPIEL"},
        }},
        {21, {
            {-134, -67, "STRECKE"},
            {-134, -48, "ZEIT", -18, "GESAMT|RUNDE"},
        }},
        {22, {
            {-123, -36, "SPIEL-OPTIONEN"},
            {-123, -17, "GRAFIK-OPTIONEN"},
            {-123, 2, "SOUND-OPTIONEN"},
            {-123, 21, "SPIELER 1 OPTIONEN"},
            {-123, 40, "SPIELER 2 OPTIONEN"},
            {-123, 59, "EINSTELLUNGEN LcSCHEN"},
            {-123, 78, "GEISTERWAGEN-RESET"},
        }},
        {23, {
            {-77, -28, "EINZELSPIELER"},
            {-77, -9, "MEHRSPIELER"},
            {-77, 10, "OPTIONEN"},
            {-77, 29, "REKORDE"},
            {-77, 48, "BEENDEN"},
        }},
    },
    {
        {0, {
            {-20, 15, "SI"},
            {-20, 34, "NO"},
        }},
        {7, {
            {-143, -74, "GIRA A SIN."},
            {-143, -55, "GIRA A DESTRA"},
            {-143, -36, "ACCELERA"},
            {-143, -17, "FRENA"},
            {-143, 2, "AUM. MARCIA"},
            {-143, 21, "SCALA MARCIA"},
            {-143, 40, "TURBO"},
            {-143, 59, "VIS. POST."},
        }},
        {9, {
            {-139, -28, "DIFFICOLTA", 4, "PRINCIPIANTE|DILETTANTE|PRO|SPECCHIO"},
            {-139, -9, "FANTASMA", 4, "NO|SI"},
            {-139, 10, "OSTACOLI", 4, "NO|SI"},
        }},
        {10, {
            {-140, -28, "RISOLUZIONE", 37, "320X200|640X480|800X600"},
            {-140, -9, "DIM. VIDEATA", 37, "MINI|PICCOLA|MEDIA|GRANDE"},
            {-140, 10, "MIP MAPPING", 37, "NO|SI"},
            {-140, 29, "PROSP. POLIG.", 37, "NO|SI"},
            {-140, 48, "SEGNI", 37, "NO|SI"},
            {-140, 67, "FUMO", 37, "NO|SI"},
        }},
        {11, {
            {-138, -28, "MUSICA CD", 14, "NO|SI"},
            {-138, -9, "VOLUME SFX", 14, "0|1|2|3|4|5|6|7|8|9|10"},
            {-138, 10, "BRANO CD", 14, "A CASO|PREDEFINITO|1|2|3|4|5|6|7"},
        }},
        {12, {
            {-134, -36, "NOME"},
            {-134, -17, "CAMBIO", 4, "MANUALE|AUTOMATICO"},
            {-134, 2, "COMANDI", 4, "TASTIERA|JOYSTICK|PEDALI|PULSANTIERA"},
            {-134, 21, "ACC. AUTO", 4, "NO|SI"},
            {-134, 40, "CONFIG. TASTIERA"},
            {-134, 59, "CALIB. JOYSTICK"},
            {-134, 78, "CALIB. PEDALI"},
        }},
        {18, {
            {-118, -28, "CAMPIONATO"},
            {-118, -9, "GARA SINGOLA"},
            {-118, 10, "PROVE CRONOMETRATE"},
            {-118, 29, "MODALITA INSEGUIMENTO"},
        }},
        {20, {
            {-76, -28, "VIDEATA DIVISA"},
            {-76, -9, "PARTITA IN RETE"},
        }},
        {21, {
            {-133, -67, "PISTA"},
            {-133, -48, "TEMPO", -40, "TOTALE|GIRO"},
        }},
        {22, {
            {-125, -36, "OPZIONI DI GIOCO"},
            {-125, -17, "OPZIONI GFX"},
            {-125, 2, "OPZIONI SONORE"},
            {-125, 21, "OPZIONI GIOCATORE 1"},
            {-125, 40, "OPZIONI GIOCATORE 2"},
            {-125, 59, "RIPRISTINA IMPOSTAZIONI"},
            {-125, 78, "RES. VETTURA FANTASMA"},
        }},
        {23, {
            {-93, -28, "GIOCATORE SINGOLO"},
            {-93, -9, "MULTIGIOCATORE"},
            {-93, 10, "OPZIONI"},
            {-93, 29, "TEMPI MIGLIORI"},
            {-93, 48, "ESCI"},
        }},
    },
    {
        {0, {
            {-20, 15, "SI"},
            {-20, 34, "NO"},
        }},
        {7, {
            {-141, -74, "IZQUIERDA"},
            {-141, -55, "DERECHA"},
            {-141, -36, "ACELERAR"},
            {-141, -17, "FRENO"},
            {-141, 2, "SUBIR MARCHA"},
            {-141, 21, "BAJAR MAR."},
            {-141, 40, "TURBO"},
            {-141, 59, "VISTA TRAS."},
        }},
        {9, {
            {-122, -28, "DIFICULTAD", 40, "NOVATO|AMATEUR|PRO|ESPEJO"},
            {-122, -9, "FANTASMA", 40, "NO|SI"},
            {-122, 10, "OBSTACULOS", 40, "NO|SI"},
        }},
        {10, {
            {-131, -28, "RESOLUCION", 28, "320X200|640X480|800X600"},
            {-131, -9, "PANTALLA", 28, "DIMINUTA|PEQUEfA|MEDIO|ENTERA"},
            {-131, 10, "MIP MAPPING", 28, "OFF|ON"},
            {-131, 29, "PERSP. POLY", 28, "OFF|ON"},
            {-131, 48, "MARCAS", 28, "OFF|ON"},
            {-131, 67, "HUMO", 28, "NO|SI"},
        }},
        {11, {
            {-142, -28, "MUSICA CD", 30, "NO|SI"},
            {-142, -9, "VOL. EFECTOS", 30, "0|1|2|3|4|5|6|7|8|9|10"},
            {-142, 10, "PISTA CD", 30, "ALEATORIA|POR DEF.|1|2|3|4|5|6|7"},
        }},
        {12, {
            {-122, -36, "NOMBRE"},
            {-122, -17, "CAMBIO", 25, "MANUAL|AUTO"},
            {-122, 2, "CONTROLES", 25, "TECLADO|JOYSTICK|PEDALES|JOYPAD"},
            {-122, 21, "AUTO ACC", 25, "NO|SI"},
            {-122, 40, "CONFIG TECLADO"},
            {-122, 59, "CALIB JOYSTICK"},
            {-122, 78, "CALIB PEDALES"},
        }},
        {18, {
            {-74, -28, "CAMPEONATO"},
            {-74, -9, "CARRERA UNICA"},
            {-74, 10, "TIEMPO"},
            {-74, 29, "PERSECUCION"},
        }},
        {20, {
            {-76, -28, "PARTIR PANTALLA"},
            {-76, -9, "JUEGO EN RED"},
        }},
        {21, {
            {-125, -67, "PISTA"},
            {-125, -48, "TIEMPO", -26, "TOTAL|VUELTA"},
        }},
        {22, {
            {-120, -36, "OPCIONES DE JUEGO"},
            {-120, -17, "OPCIONES GFX"},
            {-120, 2, "OPCIONES DE SONIDO"},
            {-120, 21, "OPCIONES JUGADOR 1"},
            {-120, 40, "OPCIONES JUGADOR 2"},
            {-120, 59, "RECUPERAR VALORES"},
            {-120, 78, "RESET COCHE FANTASMA"},
        }},
        {23, {
            {-77, -28, "UN JUGADOR"},
            {-77, -9, "MULTIJUGADOR"},
            {-77, 10, "OPCIONES"},
            {-77, 29, "MEJORES TIEMPOS"},
            {-77, 48, "SALIR"},
        }},
    },
    {
        {0, {
            {-20, 15, "JA"},
            {-20, 34, "NEJ"},
        }},
        {7, {
            {-133, -74, "VbNSTER"},
            {-133, -55, "HcGER"},
            {-133, -36, "ACCELERERA"},
            {-133, -17, "BROMSA"},
            {-133, 2, "VbXLA UPP"},
            {-133, 21, "VbXLA NER"},
            {-133, 40, "TURBO"},
            {-133, 59, "BACKSPEGEL"},
        }},
        {9, {
            {-104, -28, "NIVa", 8, "NYBcRJARE|AMATcR|PROFF.|SPEGLAT"},
            {-104, -9, "SPcKBIL", 8, "AV|Pa"},
            {-104, 10, "HINDER", 8, "AV|Pa"},
        }},
        {10, {
            {-138, -28, "UPPLcSNING", 36, "320X200|640X480|800X600"},
            {-138, -9, "SKbRMSTORL.", 36, "PYTTE|LITEN|MEDIUM|HELSKbRM"},
            {-138, 10, "MIP-MAPPNING", 36, "AV|Pa"},
            {-138, 29, "PERSP. POLY", 36, "AV|Pa"},
            {-138, 48, "SLADDSPaR", 36, "AV|Pa"},
            {-138, 67, "RcK", 36, "AV|Pa"},
        }},
        {11, {
            {-131, -28, "CD-MUSIK", 42, "AV|Pa"},
            {-131, -9, "LJUDEFF.VOL.", 42, "0|1|2|3|4|5|6|7|8|9|10"},
            {-131, 10, "CD-SPaR", 42, "SLUMP|FcRVALT|1|2|3|4|5|6|7"},
        }},
        {12, {
            {-128, -36, "NAMN"},
            {-128, -17, "VbXELLaDA", 18, "MANUELL|AUTOMAT"},
            {-128, 2, "STYRDON", 18, "TANGENTER|JOYSTICK|PEDALER|JOYPAD"},
            {-128, 21, "AUTO-ACC.", 18, "AV|Pa"},
            {-128, 40, "TANGENTBORDSINST."},
            {-128, 59, "KALIBRERA JOYSTICK"},
            {-128, 78, "KALIBRERA PEDALER"},
        }},
        {18, {
            {-74, -28, "MbSTERSKAP"},
            {-74, -9, "SEPARAT LOPP"},
            {-74, 10, "TIDSMATCH"},
            {-74, 29, "FcRFcLJELSE"},
        }},
        {20, {
            {-76, -28, "DELAD SKbRM"},
            {-76, -9, "NbTVERKSSPEL"},
        }},
        {21, {
            {-122, -67, "BANA"},
            {-122, -48, "TID", -40, "TOTAL|VARV"},
        }},
        {22, {
            {-93, -36, "SPELINST."},
            {-93, -17, "GRAFIKINST."},
            {-93, 2, "LJUDINST."},
            {-93, 21, "SPELARE 1 INST."},
            {-93, 40, "SPELARE 2 INST."},
            {-93, 59, "aTERSTbLL INST."},
            {-93, 78, "aTERSTbLL SPcKBIL"},
        }},
        {23, {
            {-77, -28, "EN SPELARE"},
            {-77, -9, "FLERA SPELARE"},
            {-77, 10, "INSTbLLNINGAR"},
            {-77, 29, "BbSTA TIDER"},
            {-77, 48, "AVSLUTA"},
        }},
    },
    {
        {0, {
            {-20, 15, "OUI"},
            {-20, 34, "NON"},
        }},
        {7, {
            {-135, -74, "GAUCHE"},
            {-135, -55, "DROITE"},
            {-135, -36, "ACCELERER"},
            {-135, -17, "FREINER"},
            {-135, 2, "VITESSE SUP."},
            {-135, 21, "VITESSE INF."},
            {-135, 40, "TURBO"},
            {-135, 59, "VUE ARRIERE"},
        }},
        {9, {
            {-111, -28, "DIFFICULTE", 34, "DEBUTANT|AMATEUR|PRO|MIRROIR"},
            {-111, -9, "FANTOME", 34, "NON|OUI"},
            {-111, 10, "OBSTACLES", 34, "NON|OUI"},
        }},
        {10, {
            {-133, -28, "RESOLUTION", 35, "320X200|640X480|800X600"},
            {-133, -9, "TAILLE ECRAN", 35, "VIGNETTE|PETIT|MOYEN|GRAND"},
            {-133, 10, "LISSAGE", 35, "NON|OUI"},
            {-133, 29, "POLY. PERSP.", 35, "NON|OUI"},
            {-133, 48, "TRACES", 35, "NON|OUI"},
            {-133, 67, "FUMEE", 35, "NON|OUI"},
        }},
        {11, {
            {-127, -28, "MUSIQUE CD", 28, "NON|OUI"},
            {-127, -9, "VOL. EFFETS", 28, "0|1|2|3|4|5|6|7|8|9|10"},
            {-127, 10, "PISTE CD", 28, "ALEATOIRE|DEFAUT|1|2|3|4|5|6|7"},
        }},
        {12, {
            {-130, -36, "NOM"},
            {-130, -17, "BOITE DE VIT.", 31, "MANUEL|AUTO"},
            {-130, 2, "CONTROLES", 31, "CLAVIER|JOYSTICK|VOLANT|JOYPAD"},
            {-130, 21, "ACC. AUTO", 31, "NON|OUI"},
            {-130, 40, "CONFIG CLAVIER"},
            {-130, 59, "CALIBRER JOYSTICK"},
            {-130, 78, "CALIBRER VOLANT"},
        }},
        {18, {
            {-74, -28, "CHAMPIONNAT"},
            {-74, -9, "COURSE UNIQUE"},
            {-74, 10, "TEMPS LIMITE"},
            {-74, 29, "MODE POURSUITE"},
        }},
        {20, {
            {-76, -28, "ECRAN DIVISE"},
            {-76, -9, "JEU EN RESEAU"},
        }},
        {21, {
            {-133, -67, "CIRCUIT"},
            {-133, -48, "TEMPS", -27, "TOTAL|TOUR"},
        }},
        {22, {
            {-132, -36, "OPTIONS DE JEU"},
            {-132, -17, "OPTIONS D'AFFICHAGE"},
            {-132, 2, "OPTIONS SONORES"},
            {-132, 21, "OPTIONS JOUEUR 1"},
            {-132, 40, "OPTIONS JOUEUR 2"},
            {-132, 59, "RESTAURER PARAMETRES"},
            {-132, 78, "REINIT. VOITURE FANTOME"},
        }},
        {23, {
            {-77, -28, "JEU EN SOLO"},
            {-77, -9, "MULTI JOUEURS"},
            {-77, 10, "OPTIONS"},
            {-77, 29, "MEILLEURS TEMPS"},
            {-77, 48, "QUITTER"},
        }},
    },
};
} // namespace rd::menu_data
