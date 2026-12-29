#ifndef CONFIG_H
#define CONFIG_H

// Reference Configuration Header (Mirrors ESP32_SmartEnv_Cloud.ino)
#define BLYNK_TEMPLATE_ID         "TMPL68qnfeq_C"
#define BLYNK_TEMPLATE_NAME       "ESP32 Home Automation "
#define BLYNK_AUTH_TOKEN          "GCpqNk8PODnfv9sGSPTZPqlu3Z2djQCD"
#define BLYNK_SERVER              "sgp1.blynk.cloud"

// Blynk Datastreams (Template TMPL68qnfeq_C):
//   V0 = Switch 1 (Relay 1 / Pin 13, Integer 0..1)
//   V1 = Switch 2 (Relay 2 / Pin 12, Integer 0..1)
//   V2 = Temperature (°C, Double 0..50)
//   V3 = Humidity (%, Integer 0..100)
//   V4 = Ambient Light (LDR Raw, Double 0..4095)

#define THINGSPEAK_WRITE_API_KEY  "O3VELJLRQN36OVX2"

// Hardware Pins
#define PIN_LDR                   36
#define PIN_DHT                   32
#define PIN_RELAY_1               13
#define PIN_RELAY_2               12
#define PIN_BTN_1                 16
#define PIN_BTN_2                 17
#define PIN_I2C_SDA               21
#define PIN_I2C_SCL               22

// Default Thresholds
#define DEFAULT_LDR_THRESHOLD     2000
#define DEFAULT_TEMP_THRESHOLD_C  25.0f

#endif // CONFIG_H
