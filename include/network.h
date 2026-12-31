#pragma once
#include <Arduino.h>
#include "protocol.h"

enum class NetResult { Ok, Config, Wifi, Clock, TlsHttp, Auth, RateLimit, Server, BadResponse };
bool prepareNetwork(NetResult& error);
NetResult sendPhoto(uint8_t* jpeg, size_t length, Prediction& prediction);
NetResult testServer();
const char* networkError(NetResult error);
