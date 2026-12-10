# Repetor MeshCore pe HTCC-AM01 – pregătire

Proiect: https://github.com/atomozero/CubeCellMeshCore (v0.8.0, MIT). Lucrul pentru AM01 e pe ramura locală `am01`.

## Ce am schimbat față de original

- Două variante noi în `platformio.ini`:

  | Variantă | Pentru |
  |---|---|
  | `cubecell_module` | HTCC-AM01 |
  | `cubecell_module_v2` | HTCC-AM01 V2 |

  Amândouă au LED-ul NeoPixel oprit (`-D MC_NO_NEOPIXEL`), pentru că modulul nu are LED.
- `src/main.h` și `src/core/globals.h`: LED-ul NeoPixel se poate opri prin `MC_NO_NEOPIXEL`.
- Amândouă variantele compilează: Flash 87,7 %, RAM 52,3 %.

## Înainte de cumpărare / la primire

- Pe modul trebuie să scrie **868** (EU). Varianta 433~510 sau „AT only” (CN470) NU e bună.
- **V1 sau V2:** verifică ce scrie pe modul și alege varianta de compilare potrivită.

## Legături pentru flash (pinii din harta Heltec AM01_V2)

| Adaptor USB-serial 3,3 V | AM01 |
|---|---|
| 3V3 | pin 1 (3V3) |
| GND | pin 2 (GND) |
| RX  | pin 3 (UART_TX) |
| TX  | pin 4 (UART_RX) |
| –   | pin 21 (RST): atingi scurt la GND ca să intre în bootloader |
| –   | pin 22 (LoRa_ANT) sau conectorul u.FL: **antena se pune obligatoriu înainte de pornire** |

**Cu o placă ESP32 DevKit în loc de adaptor:**
- leagă EN la GND;
- leagă TX0 la pin 3 și RX0 la pin 4, drept, nu încrucișat.

**Cu FT232RL:**
- jumperul se pune pe **3,3 V**;
- TXD la pin 4, RXD la pin 3, GND la pin 2;
- alimentarea pe pin 1 vine de la o sursă separată de 3,3 V (de exemplu AMS1117 de la 5 V), pentru că ieșirea de 3,3 V a FT232RL dă doar ~50 mA, prea puțin când modulul emite;
- opțional, DTR printr-un condensator de 100 nF la pin 21 (RST), pentru reset automat.

## Ce a mers în practică (10.12.2026)

- **Pinul USER pentru bootloader e pin 18 (GPIO0) la GND în timpul resetului.** Așa a mers în practică.
  - În `pins_arduino.h` apare `USER_KEY = P3_3` (pin 5), dar pin 5 n-a fost încercat.
- **Bootloader-ul își alege viteza după primul mesaj primit.** CubeCellflash trimite la 921600, deci trebuie să fie primul care vorbește cu modulul după repornire.
  - Dacă altcineva a trimis înainte la 115200, unealta dă eroarea „found 0x80”. Atunci repornești modulul (scoți și pui la loc 3V3) și rulezi direct CubeCellflash.
- **Varianta pe rețeaua plăcilor HT-M2808:** `pio run -e cubecell_module_125k` (869.525 / 125k / SF8 / CR8).
- **Pașii:**
  1. Ții pin 5 la GND.
  2. Dai reset (RST la GND, sau `AT+RESET=1` din firmware-ul de fabrică). Modulul scrie `bootloader Rev 1.0` și rămâne în bootloader.
  3. Iei firul de pe pin 5.
  4. Rulezi:
     ```
     CubeCellflash.exe -serial COMx .pio\build\cubecell_module\firmware.cyacd
     ```
- **Adaptorul:**
  - Folosește un ESP32 DevKit cu CP2102 și EN la GND.
  - FT232-urile false merg prost: au nevoie de driverul vechi și au pinii DTR/RTS încurcați.
- **Alimentarea** se ia din 3V3-ul DevKit-ului, nu din FT232: ieșirea de 3,3 V a FT232 cade și adaptorul se deconectează.

## Flash

```
cd C:\Users\123\CubeCellMeshCore
pio run -e cubecell_module -t upload --upload-port COMx
```

Dacă nu intră în bootloader, dai reset (RST la GND) chiar când începe încărcarea.

## Prima configurare (consolă serială, 115200)

```
set name RO-Repetor-xx
set lat 4x.xxxx
set lon 2x.xxxx
password admin <parola>
password guest <parola>
save
```

## Radio

- **Rețeaua MeshCore RO:** 869,618 MHz, BW 62,5k, SF8, CR 4/8. Sunt setările implicite ale firmware-ului, deci nu schimbi nimic.
- **Plăcile HT-M2808:** merg doar la BW ≥ 125k (869,525 / 125k / SF8 / CR8). Repetorul nu le aude dacă rămâne pe 62,5k. Ca să vorbească cu ele, trebuie trecut pe 125k cu `tempradio` sau `set freq`.

## De verificat pe modul

- **Citirea bateriei:** e făcută pentru placa AB01. Pe AM01 depinde cum e legată bateria; se corectează cu `set adc.multiplier`.
- **Consumul în somn:** pe AM01 n-are LED și nici regulator pe placă, deci ar trebui să fie mai mic decât pe AB01.
