#pragma once
// Copy net_secrets.example.h to net_secrets.h; fill your own private PIN/AP password.
// That optional file is gitignored. Without a valid PIN, radios stay offline.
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
