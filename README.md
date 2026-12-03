# ESP-IDF MPU6050 Implementation

An embedded systems laboratory project demonstrating communication between an ESP32 and an MPU6050 inertial measurement unit (IMU) using ESP-IDF v6.0.1 and the I²C master driver.

## Project Description

The ESP32 reads the MPU6050's three-axis accelerometer, three-axis gyroscope, and internal temperature sensor through I²C. The application directly accesses the sensor registers, converts the raw 16-bit measurements into physical units, and displays the results in the serial monitor approximately every second.

- Acceleration (X, Y, Z): **g**
- Angular velocity (X, Y, Z): **degrees per second (°/s)**
- Internal sensor temperature: **°C**
- I²C clock: **100 kHz**
- Accelerometer range: **±2 g**
- Gyroscope range: **±250 °/s**

The objective is to demonstrate sensor initialization, register-level communication, data acquisition, unit conversion, and periodic monitoring using ESP-IDF and FreeRTOS.

## Materials Used

| Component | Quantity | Purpose |
| --- | ---: | --- |
| ESP32 development board (ESP-32U module) | 1 | Main microcontroller |
| MPU6050 sensor module | 1 | Measures acceleration, angular velocity, and internal temperature |
| Perforated prototype board (perfboard) | 1 | Mounts the components |
| Connecting wires | As needed | Power and I²C connections |
| USB data cable | 1 | Power, firmware upload, and serial communication |
| Computer | 1 | Development, compilation, flashing, and monitoring |

### Software Requirements

- ESP-IDF v6.0.1 with its installed toolchain
- ESP-IDF terminal (PowerShell on Windows)
- USB serial driver for the ESP32 board, if required
- Git (if cloning the repository)

## Pin Mapping

| MPU6050 Pin | ESP32 Pin | Function |
| --- | --- | --- |
| VCC | 3.3V | Power supply |
| GND | GND | Common ground |
| SDA | GPIO21 | I²C serial data |
| SCL | GPIO22 | I²C serial clock |
| AD0 | Low (default address) | Selects address `0x68` |
| INT | Not used | Interrupt output; the application uses polling |
| XDA, XCL | Not used | Auxiliary I²C interface |

The program probes `0x68` first and `0x69` if necessary. The demonstrated device responds at `0x68` and returns `WHO_AM_I = 0x68`. The I²C address and device identification register are separate concepts.

## Process Flow

```mermaid
flowchart TD
    A([Start]) --> B[Initialize ESP32 I2C bus 0]
    B --> C[Probe addresses 0x68 and 0x69]
    C --> D{Sensor detected?}
    D -- No --> E[Log error and stop]
    D -- Yes --> F[Register I2C device and read WHO_AM_I]
    F --> G{Device ID is 0x68?}
    G -- No --> E
    G -- Yes --> H[Wake sensor and configure ranges]
    H --> I[Wait 100 ms]
    I --> J[Read 14 bytes starting at register 0x3B]
    J --> K{Read successful?}
    K -- Yes --> L[Combine bytes and convert measurements]
    L --> M[Print acceleration, gyro and temperature]
    K -- No --> N[Log read error]
    M --> O[Wait 1 second]
    N --> O
    O --> J
```

### Sensor Data Processing

The application reads 14 consecutive bytes beginning at `ACCEL_XOUT_H` (`0x3B`). Each measurement consists of a high byte and a low byte, combined into a signed 16-bit integer.

| Byte indexes | Measurement | Conversion |
| --- | --- | --- |
| 0–5 | Acceleration X, Y, Z | `raw / 16384.0` (g) |
| 6–7 | Internal temperature | `raw / 340.0 + 36.53` (°C) |
| 8–13 | Angular velocity X, Y, Z | `raw / 131.0` (°/s) |

The conversion factors correspond to the configured sensor ranges. FreeRTOS `vTaskDelay()` controls the approximately one-second polling interval. Sensor read failures are logged and retried on the next iteration.

## Project Structure

```text
ESP-IDF_MPU6050_Implementation/
├── CMakeLists.txt
├── README.md
├── main/
│   ├── CMakeLists.txt
│   └── mpu6050.c
└── docs/
    └── images/
        ├── hardware-horizontal.webp
        ├── hardware-vertical.webp
        ├── esp-idf-boot.webp
        └── sensor-readings.webp
```

| File | Description |
| --- | --- |
| `CMakeLists.txt` | Initializes the ESP-IDF project build system. |
| `main/CMakeLists.txt` | Registers `mpu6050.c` and its `esp_driver_i2c` dependency. |
| `main/mpu6050.c` | Contains I²C initialization, sensor detection, register access, conversions, and serial logging. |
| `README.md` | Project instructions and documentation. |
| `docs/images/` | Hardware photographs and screenshots of the actual test. |

ESP-IDF generates `sdkconfig` and the `build/` directory during configuration and compilation.

## How to Run

### 1. Connect the hardware

Connect the MPU6050 according to the pin mapping. Plug the ESP32 into the computer with a USB data cable.

### 2. Open the ESP-IDF terminal

Open Espressif Installation Manager, select ESP-IDF v6.0.1, and open its IDF terminal. Verify the environment:

```powershell
idf.py --version
```

### 3. Navigate to the project

For the local Desktop installation:

```powershell
cd "$env:USERPROFILE\Desktop\ESP-IDF_MPU6050_Implementation"
```

If the project is stored elsewhere, navigate to its actual location instead.

### 4. Configure and build

```powershell
idf.py set-target esp32
idf.py build
```

### 5. Flash and monitor

```powershell
idf.py -p COM12 flash monitor
```

Replace `COM12` if Windows assigns a different serial port (check Device Manager). Close any other serial monitor before flashing. Press `Ctrl+]` to exit the ESP-IDF monitor.

## Documentation and Test Results

### Hardware Setup

The ESP32 and MPU6050 are mounted on a perforated prototype board. The USB cable powers the ESP32 and provides the serial connection. The illuminated LEDs indicate that the modules are powered.

![ESP32 and MPU6050 mounted on a prototype board](docs/images/hardware-horizontal.webp)

<img src="docs/images/hardware-vertical.webp" alt="Vertical view of the ESP32 and MPU6050 assembly" width="280">

### ESP-IDF Boot and Initialization

The serial monitor shows ESP-IDF v6.0.1 booting the `mpu6050` application. The boot log provides firmware, chip, flash, partition, and memory initialization information.

![ESP-IDF boot log and application initialization](docs/images/esp-idf-boot.webp)

### Live MPU6050 Sensor Readings

The serial monitor confirms that the sensor responds at address `0x68` and reports `WHO_AM_I: 0x68`. Acceleration, angular velocity, and temperature are printed at approximately one-second intervals.

![Actual MPU6050 acceleration, gyroscope and temperature readings](docs/images/sensor-readings.webp)

Representative line from the recorded output:

```text
I (315) MPU6050: Address: 0x68, WHO_AM_I: 0x68
I (2415) MPU6050: Accel (g): X=-0.18 Y=-0.11 Z=0.64 | Gyro (deg/s): X=0.28 Y=-3.07 Z=0.01 | Temp=31.5 C
```

The output demonstrates successful I²C communication and continuous sensor data acquisition. The recorded internal temperature ranges from approximately 31.5 to 31.9 °C. The readings change over time; however, this test does not establish measurement accuracy or calibration. A stationary accelerometer should have a magnitude close to 1 g, and a stationary gyroscope should read near zero. The observed offsets warrant calibration or further sensor checks before precision measurements. Temperature refers to the sensor chip, not ambient room temperature.

## Conclusion

The implementation successfully demonstrates how an ESP32 can acquire and display MPU6050 motion and temperature measurements using ESP-IDF. Direct register access allows the application to control sensor configuration, retrieve raw data, and convert measurements into meaningful units for real-time monitoring.

## References

- [ESP-IDF I²C Master Driver Documentation (v6.0.1)](https://docs.espressif.com/projects/esp-idf/en/v6.0.1/esp32/api-reference/peripherals/i2c.html)
- [MPU-6000/MPU-6050 Register Map](https://invensense.tdk.com/wp-content/uploads/2015/02/MPU-6000-Register-Map.pdf)
