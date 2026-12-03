Recovered from conversation: main source copied with I2C_NUM_0 compiler fix; root CMakeLists reconstructed. Original sdkconfig unavailable. Temperature retained. ESP-IDF v6.0.1. Extract to Desktop. In IDF PowerShell:
cd $env:USERPROFILE\Desktop\mpu6050
idf.py set-target esp32
idf.py build
idf.py -p COM12 flash monitor
Change COM12 if necessary. Not built or hardware-tested in this recovery. Wiring: 3V3, GND, SDA GPIO21, SCL GPIO22.
