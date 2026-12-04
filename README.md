# Ventanas Automatizadas IoT

## ¿De qué trata el proyecto?

Proyecto universitario (CUN) que simula un sistema de ventanas automáticas.

El sistema funciona así:

1. Un **ESP32** (que en esta simulación se emula con **Wokwi**) se **conecta a internet** por WiFi.
2. El **sensor de luz** detecta los **cambios de luminosidad** del ambiente.
3. Dependiendo del nivel de luz detectado, el programa **abre o cierra** las ventanas. En esta simulación, las ventanas están controladas por **servomotores**.
4. El ESP32 **envía los registros** (logs de monitoreo) a un **workflow de Pipedream**.
5. Ese workflow **formatea la información** y la **guarda en una hoja de cálculo de Google** (Google Sheets).

## ¿Cómo decide abrir o cerrar las ventanas?

El comportamiento del sistema está basado en un **umbral de luz**:

- Si el nivel de luz está **por encima de los 380 lux** (73%), el sistema considera que hay suficiente luz y **abre las ventanas**.
- Si el nivel de luz está **por debajo de los 380 lux** (72%), el sistema considera que ya no hay suficiente luz y **cierra las ventanas**.

## Flujo de datos

```
ESP32  →  Pipedream  →  Google Sheets
```

1. El ESP32 envía un mensaje con los datos del monitoreo (nivel de luz, estado de las ventanas, etc.) al endpoint de Pipedream.
2. Pipedream recibe el mensaje, lo procesa y lo envía a Google Sheets.
3. Google Sheets recibe los datos y los **guarda en la hoja de cálculo** (Logger - Ventanas - ESP32) de Google.

## Tecnologías utilizadas

- **Microcontrolador:** ESP32
- **Emulación:** Wokwi
- **Sensores y actuadores:** sensor de luz (LDR), servomotores
- **Programación:** C++ (Arduino)
- **Plataformas y servicios:** Pipedream, Google Sheets

## Archivos del proyecto

- `esp32.c++`: código principal del ESP32. Aquí se lee el sensor de luz, se controlan los servomotores y se envían los datos.
- `formatter_pipedream.js`: workflow de Pipedream que recibe y formatea la información antes de enviarla.
- `callback_google.js`: script de Google Apps Script que recibe los datos y los guarda en Google Sheets. (Ya no se usa en el workflow)
