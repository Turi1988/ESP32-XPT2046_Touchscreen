// ============================================================================
//  PIN-BELEGUNG – zentrale Uebersicht und einzige Aenderungsstelle
//  Datei: esp32-tft-pins.ino
//
//  Alle festen GPIO-Zuweisungen des Projekts stehen hier.
//  Andere .ino-Dateien nutzen diese Defines; aendere Pins nur hier.
//
//  Hinweis Display (ILI9341): CS / DC / RST werden in der TFT_eSPI-
//  Bibliothek (User_Setup.h) gesetzt, nicht in diesem Sketch.
//
//  Gemeinsamer SPI-Bus (Display + Touch + SD):
//    SCK  = GPIO18
//    MOSI = GPIO23
//    MISO = GPIO19
// ============================================================================

#ifndef ESP32_TFT_PINS_H
#define ESP32_TFT_PINS_H

// ---------- SPI gemeinsam (Display / Touch / SD) ----------
// (nur Dokumentation; SPI wird von TFT_eSPI / SD-Lib initialisiert)
#define PIN_SPI_SCK           18
#define PIN_SPI_MOSI          23
#define PIN_SPI_MISO          19

// ---------- Touch XPT2046 ----------
#define TOUCH_CS_PIN          27
// Touch IRQ derzeit unbenutzt

// ---------- SD-Karte (Slot am Display-Modul) ----------
#define SD_CS_PIN             14

// ---------- LED-Streifen SK6812 / WS2814 RGBW ----------
// Data-In am Strip = LED-Index 0 (erste LED ab Signal-/Spannungseingang)
#define LED_PIN               25
#define LED_ANZAHL            6
// Adress-Mapping Status-LEDs (Index 0 = erste LED am Data-In)
#define LED_ADR_WLAN          0
#define LED_ADR_BT            1
#define LED_ADR_SD            2
#define LED_ADR_AKKU          3
#define LED_ADR_OTA           4
#define LED_ADR_ALLGEMEIN     5

// ---------- Feedback: Vibration + Buzzer ----------
#define VIBE_PIN              26
#define BUZZER_PIN            32

// ---------- Akku-Messung (ADC) ----------
// GPIO35 = ADC1_CH7, nur Eingang. Ideal: Spannungsteiler 2:1 von Batterie.
// Ohne Teiler: max. ~3.3 V am Pin, sonst ESP32-Schadenrisiko!
#define AKKU_ADC_PIN          35
#define AKKU_MV_LEER          3000   // mV am ADC bei leerer Zelle (nach Teiler)
#define AKKU_MV_VOLL          4200   // mV am ADC bei voller Zelle (nach Teiler)

#endif // ESP32_TFT_PINS_H
