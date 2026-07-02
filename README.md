## Software Versions

| Software | Version |
|-----------|---------|
| Python | 3.13.5 |
| FFmpeg | 8.1.1 |
| Ollama | 0.30.8 |
| Flask | 3.1.3 |
| Faster-Whisper | 1.2.1 |
| gTTS | 2.5.4 |
| Arduino IDE | 2.3.10 |
| ESP32 Arduino Core | 3.3.10 |
------------------------------------
USE CASE OF PINS

| **Pin / Connector**                 | **Purpose / Use Case**                                                                       |
| ----------------------------------- | -------------------------------------------------------------------------------------------- |
| **J8 (Battery Connector)**          | Supplies battery power to the ESP32 board for portable operation.                            |
| **J1 (Charging Adapter Connector)** | Provides charging input for the onboard battery and powers the system.                       |
| **J7 (Speaker Connector)**          | Connects the external speaker to enable audio output from the ESP32.                         |
| **JP1 (Power ON/OFF Switch)**       | Controls the power supply to turn the ESP32 board on or off.                                 |
| **J6 Pin 2 (UART_TXD)**             | Transmits serial data from the ESP32 to the FTDI programmer for debugging and communication. |
| **J6 Pin 3 (UART_RXD)**             | Receives serial data from the FTDI programmer during firmware uploading.                     |
| **J6 Pin 4 (RTS)**                  | Provides the Reset (RTS) control signal for automatic ESP32 programming.                     |
| **J6 Pin 5 (DTR)**                  | Places the ESP32 into bootloader mode during firmware upload.                                |
| **J6 Pin 6 (GND)**                  | Provides a common ground reference between the ESP32 board and the FTDI programmer.          |
| **GPIO16**                          | Generates the I2S Serial Clock (SCK/BCLK) signal for the INMP441 microphone.                 |
| **GPIO17**                          | Generates the I2S Word Select (WS/LRCLK) signal to synchronize microphone audio data.        |
| **GPIO36**                          | Receives digital audio data (SD) transmitted from the INMP441 microphone.                    |
| **3.3V (VCC)**                      | Supplies the required 3.3 V operating voltage to the INMP441 microphone.                     |
| **GND**                             | Provides the common electrical ground required for microphone operation.                     |
| **INMP441 VDD**                     | Power input pin of the INMP441 microphone module.                                            |
| **INMP441 GND**                     | Ground reference pin of the INMP441 microphone module.                                       |
| **INMP441 SCK**                     | Receives the I2S Bit Clock (BCLK) signal from the ESP32.                                     |
| **INMP441 WS**                      | Receives the I2S Word Select (WS/LRCLK) signal from the ESP32.                               |
| **INMP441 SD**                      | Transmits 24-bit digital audio samples from the microphone to the ESP32.                     |
| **INMP441 L/R**                     | Connected to Ground to configure the microphone to operate on the left audio channel.        |
