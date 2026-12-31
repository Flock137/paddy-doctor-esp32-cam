#pragma once
#include <Arduino.h>

// No trailing slash; use your actual HTTPS Funnel hostname
// DM me so I can send you the actual address
constexpr char SERVER_BASE_URL[] = "https://devicename.tailscale.ts.net/";

constexpr unsigned long WIFI_TIMEOUT_MS = 30000;
constexpr unsigned long NTP_TIMEOUT_MS = 20000;
constexpr uint16_t HTTP_TIMEOUT_MS = 60000;
constexpr int32_t CONNECT_TIMEOUT_MS = 10000;
constexpr unsigned long DEBUG_BAUD_RATE = 115200;
constexpr unsigned long TIVA_BAUD_RATE = 115200;

// AI Thinker ESP32-CAM only: these pins are also used by microSD.
// Do not initialize or use microSD while this UART is enabled.
constexpr bool ENABLE_TIVA_UART = true;
constexpr int TIVA_RX_PIN = 13;
constexpr int TIVA_TX_PIN = 14;
