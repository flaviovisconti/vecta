# VECTA – Sensore VBT per bilanciere

VECTA è un dispositivo ad anello da montare sul bilanciere come fermadisco. Misura la **velocità di esecuzione** degli esercizi (Velocity Based Training) e invia i dati via Bluetooth a un'app che li analizza ripetizione per ripetizione.

![Custodia di VECTA: sezione e misure](3d/vecta_custodia_anteprima.png)

> **Nota sullo sviluppo:** progetto realizzato con il supporto di strumenti di AI generativa (es. Claude) per la scrittura del codice e la revisione della scheda. Ideazione, scelte tecniche, ordine al produttore e test del prototipo sono stati curati da me.

## Stato

- ✅ Primo prototipo con moduli pronti (ESP32 + accelerometro) funzionante e collegato all'app via Bluetooth
- ✅ Scheda personalizzata ad anello progettata in KiCad, prodotta e assemblata da un servizio online: sensore e LED funzionanti
- ✅ Firmware modulare per la scheda finale: stima della velocità con filtro di orientamento e rilevamento automatico delle ripetizioni
- 🔄 Batteria e custodia da integrare, app da aggiornare al nuovo protocollo Bluetooth

## Hardware

| | |
|---|---|
| Microcontrollore | ESP32-C3-MINI-1 (Wi-Fi / Bluetooth LE) |
| Sensore | LSM6DSOX, accelerometro + giroscopio su I2C |
| Alimentazione | batteria LiPo (connettore JST-PH), ricarica via USB-C con MCP73831, regolatore AP2112K 3,3 V, protezione ESD USBLC6 |
| Feedback | LED RGB WS2812B-2020 |
| PCB | 2 strati, ad anello Ø 84 mm, foro centrale per bilanciere olimpico |
| Custodia | stampata in 3D, 100 mm, anello traslucido per la luce del LED, guarnizioni in TPU nel foro |

## Contenuto del repository

```
vecta_v1.kicad_pro/sch/pcb   progetto KiCad 10: schema elettrico e PCB
vecta_v1.step                modello 3D della scheda
produzione/                  Gerber, forature, distinta componenti (BOM) e posizionamento (CPL) per l'assemblaggio
3d/                          file STL della custodia da stampare in 3D e immagine con sezione e misure
firmware/                    firmware dell'ESP32, test della scheda e firmware del primo prototipo
```

## App

L'app di analisi (Next.js, MediaPipe Pose) è nel repository [powerlift-ai](https://github.com/flaviovisconti/powerlift-ai): calcola la velocità per ripetizione dai dati del sensore e analizza i video di squat e stacco (traiettoria del bilanciere, profondità dello squat, fatica per ripetizione, stima del massimale).

## Cosa ho imparato

Progettazione di uno schema elettrico e di una PCB, programmazione di un microcontrollore in C++ con FreeRTOS, preparazione dei file per la produzione e ordine a un produttore, comunicazione I2C e Bluetooth LE, elaborazione dei dati di un sensore inerziale, modellazione 3D di una custodia.
