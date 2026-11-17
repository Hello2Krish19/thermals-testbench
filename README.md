# Thermals Test Bench DAQ (Teensy 4.1)

Data acquisition firmware and hardware manual for the Purdue Electric Racing (PER) Thermals Test Bench. Logs two surface temperatures, two coolant line pressures, and coolant flow rate at 10 Hz to an onboard microSD card and USB Serial.

> Hardware note: the electrical schematic labels the microcontroller block `TEENSY_4.0`, but the physical bench uses a Teensy 4.1 (`board = teensy41`). Both boards share the same pinout for pins 0-23, 3.3V, and GND. The 4.1 adds the built-in microSD slot used for logging.

---

## 1. Wiring and Pinout

### A. Power

Two power domains share a common ground (GND):

- Microcontroller and RTD logic (3.3V via USB): neither VIN nor VUSB is wired on the harness. The Teensy is powered only through its micro-USB port. Its onboard regulator's 3.3V output powers both MAX31865 RTD amplifier boards.
- External sensor supply (5V via J9): J9 (DTM04-2P Power, Pin 1 = 5V, Pin 2 = GND) powers both pressure transducers (J1, J6) and the turbine flow meter (J8).
- Common ground: J9 Pin 2 ties into Teensy GND and all sensor/amplifier grounds.

### B. Teensy Pinout

| Subsystem | Sensor / Part | Connector | Teensy 4.1 Pin | Details |
| :--- | :--- | :--- | :--- | :--- |
| Pressure 1 | FuelTech Short Body (5005100590) | J6 (DTM04-3P) | Pin 17 (A3) | 5V supply. 15k (R1) / 10k (R2) divider scales 0.5-4.5V by 0.6x to 0.3-2.7V |
| Pressure 2 | FuelTech Short Body (5005100590) | J1 (DTM04-3P) | Pin 16 (A2) | 5V supply. 15k (R3) / 10k (R4) divider scales 0.5-4.5V by 0.6x to 0.3-2.7V |
| Flow Rate | Omega BV2000TRN100A (0.26-2.7 GPM) | J8 (DTM04-3P) | Pin 2 | 5V supply. Digital pulse output with external 2.2k pull-down (R5) to GND |
| Temp 1 (RTD 1) | HGSI SSP2-RTD PT100 (3-wire) | J5 -> J4/J7 -> J3 (MAX31865) | Pin 10 (CS) | 3-wire RTD into MAX31865 #1 |
| Temp 2 (RTD 2) | HGSI SSP2-RTD PT100 (3-wire) | J11 -> J10/J12 -> J2 (MAX31865) | Pin 9 (CS) | 3-wire RTD into MAX31865 #2 |
| Shared SPI bus | Both MAX31865 boards | J3 and J2 (DTM04-08PA) | Pins 11, 12, 13 | 11 = SDI (MOSI), 12 = SDO (MISO), 13 = CLK (SCK) |

### C. Connector Pin-by-Pin

Pressure sensors (J6 = Pressure 1, J1 = Pressure 2, DTM04-3P):
- Pin 1: 5V
- Pin 2: GND
- Pin 3: analog signal (0.5V-4.5V before the 0.6x divider)

Flow meter (J8, DTM04-3P):
- Pin 1: pulse signal
- Pin 2: GND
- Pin 3: 5V

3-wire RTDs (J5 = Temp 1, J11 = Temp 2, DTM04-3P):
- RTD+ -> J4 / J10 Pin 2
- Force+ -> J4 / J10 Pin 1
- RTD- -> J7 / J12 Pin 2

MAX31865 boards (J3 = RTD 1, J2 = RTD 2, DTM04-08PA):
- Pin 1: GND
- Pin 2: 3.3V
- Pin 3: CLK (Teensy pin 13)
- Pin 4: SDO (Teensy pin 12)
- Pin 5: SDI (Teensy pin 11)
- Pin 6: CS (Teensy pin 10 for J3, pin 9 for J2)

---

## 2. First-Time WSL Setup

1. Install PlatformIO CLI in WSL:

```bash
curl -fsSL -o get-platformio.py https://raw.githubusercontent.com/platformio/platformio-core-installer/master/get-platformio.py
python3 get-platformio.py && rm get-platformio.py
sudo ln -sf ~/.platformio/penv/bin/pio /usr/local/bin/pio
```

2. Build once to download the Teensy toolchain and the Adafruit MAX31865 library:

```bash
pio run
```

---

## 3. Flashing (WSL)

1. Plug the Teensy into your laptop with a data-capable micro-USB cable. Charge-only cables will not work.
2. In Windows PowerShell (as Administrator), find the Teensy (VID 16c0) and attach it to WSL. `--auto-attach` is needed because the Teensy re-enumerates under a new bootloader ID during upload:

```powershell
usbipd list
usbipd bind --busid <BUSID>
usbipd attach --wsl --auto-attach --busid <BUSID>
```

3. In WSL, build and upload:

```bash
pio run --target upload
```

Fallback if usbipd can't catch the bootloader: run `pio run` in WSL, open the Windows Teensy Loader app, load `\\wsl$\Ubuntu\home\sinha\PER27\thermals-testbench\.pio\build\teensy41\firmware.hex`, and press the physical Program button on the Teensy.

---

## 4. Running the Bench

1. Insert a FAT32 or exFAT microSD card (32 GB or smaller recommended) into the Teensy 4.1 slot before powering on.
2. Check that J9 (5V power), J1/J6 (pressure), J8 (flow), and J2/J3 (RTD boards) are firmly latched.
3. Power up:
   - Turn on the external 5V supply on J9.
   - Plug the Teensy into a laptop (live view plus SD logging) or a 5V USB power bank (standalone SD logging).
   - Firmware starts on USB power and appends to `datalog.csv` at 10 Hz, flushing to the card every 1.0 second.
4. Shutdown: unplug USB power first, then remove the microSD card, so the final buffer flush isn't interrupted.

---

## 5. Reading Data

### A. Getting datalog.csv off the card

1. Unplug the Teensy, remove the microSD card, and put it in a computer's SD reader.
2. Open `datalog.csv` in Excel, MATLAB, or Python (`pandas.read_csv("datalog.csv")`). Each power cycle appends a new header row and data block to the bottom of the file.

### B. Live serial monitor

```bash
pio device monitor -b 115200
```

Press Ctrl+C to exit.

### C. CSV columns and unit conversions

One row is logged every 100 ms (10 Hz).

| Column | Unit | Description |
| :--- | :--- | :--- |
| `Time(ms)` | ms | Time since Teensy boot (`millis()`). Divide by 1000 for seconds. |
| `Temp1_C` | deg C | Surface temp from RTD 1 (MAX31865 #1, RNOMINAL = 100.0 ohm, RREF = 430.0 ohm). |
| `Temp2_C` | deg C | Surface temp from RTD 2 (MAX31865 #2, same constants). |
| `Pressure1_V` | V | Actual 0.5-4.5V transducer output (firmware already divides by 0.6 to undo the resistor divider). For a 0-150 PSI sensor: PSI = (V - 0.5) x 150 / 4.0. |
| `Pressure2_V` | V | Same as above for Pressure 2. |
| `Flow_Pulses_100ms` | pulses | Turbine pulses counted in that 100 ms window. Multiply by 10 for Hz, divide by the BV2000TRN100A K-factor (pulses/gal), multiply by 60 for GPM. |

---

## 6. Troubleshooting

- "WARNING: No SD card detected" at startup: push the card in until it clicks, and make sure it's FAT32 or exFAT (NTFS is not supported).
- RTD reads -242.02 C or 988.79 C: open or shorted RTD wire on J4/J7 or J10/J12, or the 3.3V/SPI wires to J2/J3 are disconnected.
- Pressure reads 0.000 V: check that the external 5V supply on J9 is on. USB power alone does not power the pressure or flow sensors.
