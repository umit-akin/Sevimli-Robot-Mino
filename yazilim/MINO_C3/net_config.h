#pragma once
// Gercek robotta fiziksel eslestirme ve BLE kullanilir. Eski statik PIN/HTTP yolu kapali.
#if __has_include("net_secrets.h")
#include "net_secrets.h"
#endif
#ifndef MINO_ENABLE_BLE
#define MINO_ENABLE_BLE 1
#endif
#ifndef MINO_ENABLE_WIFI
#define MINO_ENABLE_WIFI 1
#endif
#ifndef MINO_BLE_START
#define MINO_BLE_START 1
#endif
#define MINO_NET_NAME "MINO-C3"
// Bircok C3 Super Mini kartinin anten devresi tam gucte kararsiz; baglanti kurulamiyor.
// Dusuk guc bunu cogu kartta cozer. Karti iyi olan WIFI_POWER_19_5dBm deneyebilir.
#ifndef MINO_WIFI_TX_POWER
#define MINO_WIFI_TX_POWER WIFI_POWER_8_5dBm
#endif
#ifndef MINO_CONTROL_PIN
#define MINO_CONTROL_PIN ""
#endif
#ifndef MINO_AP_PASSWORD
#define MINO_AP_PASSWORD ""
#endif
// STA credentials are accepted only via encrypted authenticated BLE, not compiled.

// Optional direct outbound services. No inbound HTTP server.
#ifndef MINO_ONLINE_SERVICES
#define MINO_ONLINE_SERVICES 1
#endif
#ifndef MINO_MQTT_HOST
#define MINO_MQTT_HOST ""
#endif
#ifndef MINO_MQTT_PORT
#define MINO_MQTT_PORT 8883
#endif
#ifndef MINO_MQTT_USER
#define MINO_MQTT_USER ""
#endif
#ifndef MINO_MQTT_PASSWORD
#define MINO_MQTT_PASSWORD ""
#endif
#ifndef MINO_MQTT_CA
#define MINO_MQTT_CA ""
#endif
#ifndef MINO_GITHUB_CA
#define MINO_GITHUB_CA ""
#endif
#define MINO_FW_VERSION "0.9.6"
#define MINO_FW_CODE 9006u

#ifndef MINO_AI_URL
#define MINO_AI_URL ""
#endif
#ifndef MINO_AI_CA
#define MINO_AI_CA ""
#endif
#ifndef MINO_AI_TOKEN
#define MINO_AI_TOKEN ""
#endif
