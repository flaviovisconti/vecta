# VECTA – Sensore VBT per bilanciere

VECTA è un dispositivo ad anello da montare sul bilanciere come fermadisco. Misura la **velocità di esecuzione** degli esercizi (Velocity Based Training) e invia i dati via Bluetooth a un'app che li analizza ripetizione per ripetizione.

<p align="center">
  <img src="docs/foto_vecta_custodia.jpg" width="70%" alt="Scheda VECTA montata nel guscio posteriore della custodia">
</p>
<p align="center"><sub>Il prototipo: scheda VECTA v1 assemblata e montata nel guscio della custodia stampata in 3D</sub></p>

> **Nota sullo sviluppo:** progetto realizzato con il supporto di strumenti di AI generativa (es. Claude) per la scrittura del codice e la revisione della scheda. Ideazione, scelte tecniche, ordine al produttore e test del prototipo sono stati curati da me.

## Stato

- ✅ Primo prototipo con moduli pronti (ESP32 + accelerometro) funzionante e collegato all'app via Bluetooth
- ✅ Scheda personalizzata ad anello progettata in KiCad, prodotta e assemblata da un servizio online: sensore e LED funzionanti
- ✅ Firmware modulare per la scheda finale: stima della velocità con filtro di orientamento e rilevamento automatico delle ripetizioni
- ✅ Prima versione della custodia stampata in 3D, con la scheda montata nel guscio
- 🔄 Batteria da integrare, app da aggiornare al nuovo protocollo Bluetooth

## Foto del prototipo

<p align="center">
  <img src="docs/foto_vecta_scheda.jpg" width="58%" alt="Scheda VECTA assemblata, lato componenti">
  <img src="docs/foto_vecta_componenti.jpg" width="23.5%" alt="Guscio frontale, guscio posteriore e scheda">
</p>
<p align="center"><sub>A sinistra la scheda assemblata: modulo ESP32-C3 in alto a sinistra, USB-C in basso, connettore della batteria a destra. A destra i tre pezzi: guscio frontale, guscio posteriore e scheda.</sub></p>

## Hardware

| | |
|---|---|
| Microcontrollore | ESP32-C3-MINI-1 (Wi-Fi / Bluetooth LE) |
| Sensore | LSM6DSOX, accelerometro + giroscopio su I2C |
| Alimentazione | batteria LiPo (connettore JST-PH), ricarica via USB-C con MCP73831, regolatore AP2112K 3,3 V, protezione ESD USBLC6 |
| Feedback | LED RGB WS2812B-2020 |
| PCB | 2 strati, ad anello Ø 84 mm, foro centrale per bilanciere olimpico |
| Custodia | stampata in 3D, 100 mm, anello traslucido per la luce del LED, guarnizioni in TPU nel foro |

Il progetto della scheda visto dai due lati, ricostruito dai file Gerber di produzione:

![Scheda VECTA: lato componenti e lato inferiore](docs/vecta_pcb.png)

## Custodia

Custodia stampata in 3D: guscio a 16 facce da 100 mm, anello traslucido che diffonde la luce del LED e guarnizioni in TPU che aderiscono al bilanciere.

![Custodia di VECTA: sezione e misure](3d/vecta_custodia_anteprima.png)

## Contenuto del repository

```
vecta_v1.kicad_pro/sch/pcb   progetto KiCad 10: schema elettrico e PCB
vecta_v1.step                modello 3D della scheda
produzione/                  Gerber, forature, distinta componenti (BOM) e posizionamento (CPL) per l'assemblaggio
3d/                          file STL della custodia da stampare in 3D e immagine con sezione e misure
docs/                        immagini per il README
firmware/                    firmware dell'ESP32, test della scheda e firmware del primo prototipo
```

## App

L'app di analisi (Next.js, MediaPipe Pose) è nel repository [vecta-app](https://github.com/flaviovisconti/vecta-app): riceve i dati del sensore via Bluetooth e analizza i video di squat e stacco (profondità dello squat, velocità e fatica per ripetizione).

## Cosa ho imparato

Progettazione di uno schema elettrico e di una PCB, programmazione di un microcontrollore in C++ con FreeRTOS, preparazione dei file per la produzione e ordine a un produttore, comunicazione I2C e Bluetooth LE, elaborazione dei dati di un sensore inerziale, modellazione 3D di una custodia.
