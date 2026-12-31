#pragma once
// v0.9.5: statik kontrol PIN'i ve HTTP robot kumandasi kullanilmaz.
// Mino basina 5 saniye basip birakilarak eslestirilir.
// Eski ayar dosyasi gerekmez. Robot kimligi ve sifreleme anahtari otomatik yonetilir.

// Optional direct Wi-Fi services, compile only on your own PC:
// #define MINO_ONLINE_SERVICES 1
// #define MINO_MQTT_HOST "broker.example.local" // certificate SAN must match
// #define MINO_MQTT_PORT 8883
// #define MINO_MQTT_USER "YOUR_PER_ROBOT_USER"
// #define MINO_MQTT_PASSWORD "YOUR_PRIVATE_PASSWORD"
// #define MINO_MQTT_CA R"PEM(-----BEGIN CERTIFICATE-----
// ... trusted broker CA in PEM format ...
// -----END CERTIFICATE-----)PEM"
// #define MINO_GITHUB_CA R"PEM(-----BEGIN CERTIFICATE-----
// ... trusted root CA for api.github.com ...
// -----END CERTIFICATE-----)PEM"

// #define MINO_AI_URL "https://your-trusted-service.example/ask"
// #define MINO_AI_TOKEN "PRIVATE_TOKEN_IF_NEEDED"
// #define MINO_AI_CA R"PEM(-----BEGIN CERTIFICATE-----
// ... trusted AI service CA ...
// -----END CERTIFICATE-----)PEM"
