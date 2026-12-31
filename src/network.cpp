#include "network.h"
#include "config.h"
#include "root_ca.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <time.h>
#include <cstring>

#if !__has_include("secrets.h")
#error "Copy include/secrets.example.h to include/secrets.h and fill in credentials."
#endif
#include "secrets.h"

static bool configured() {
    const String url(SERVER_BASE_URL);
    return url.startsWith("https://") && !url.endsWith("/") &&
           url.indexOf("YOUR_FUNNEL") < 0 &&
           std::strlen(WIFI_SSID) > 0 && std::strcmp(WIFI_SSID, "YOUR_WIFI_SSID") != 0 &&
           std::strcmp(WIFI_PASSWORD, "YOUR_WIFI_PASSWORD") != 0 &&
           std::strlen(API_USERNAME) > 0 && std::strlen(API_PASSWORD) > 0 &&
           std::strcmp(API_PASSWORD, "YOUR_DEVICE_PASSWORD") != 0;
}

bool prepareNetwork(NetResult& error) {
    if (!configured()) {
        error = NetResult::Config;
        return false;
    }
    if (WiFi.status() != WL_CONNECTED) {
        WiFi.mode(WIFI_STA);
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
        Serial.println("[NET] Connecting to Wi-Fi...");
        const unsigned long start = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_TIMEOUT_MS) {
            delay(250);
        }
        if (WiFi.status() != WL_CONNECTED) {
            error = NetResult::Wifi;
            return false;
        }
        Serial.print("[NET] IP: ");
        Serial.println(WiFi.localIP());
    }
    // Ensure a plausible UTC time before checking certificate validity dates.
    if (time(nullptr) < 1704067200) {
        configTime(0, 0, "pool.ntp.org", "time.google.com");
        const unsigned long start = millis();
        while (time(nullptr) < 1704067200 && millis() - start < NTP_TIMEOUT_MS) delay(250);
        if (time(nullptr) < 1704067200) {
            error = NetResult::Clock;
            return false;
        }
    }
    error = NetResult::Ok;
    return true;
}

static NetResult mapHttp(int status) {
    if (status == 200) return NetResult::Ok;
    if (status == 401 || status == 403) return NetResult::Auth;
    if (status == 429) return NetResult::RateLimit;
    if (status < 0) return NetResult::TlsHttp;
    return NetResult::Server;
}

static NetResult request(bool post, uint8_t* jpeg, size_t length, Prediction* prediction) {
    NetResult error;
    if (!prepareNetwork(error)) return error;
    WiFiClientSecure client;
    client.setCACert(ROOT_CA_CERT); // Never use setInsecure() with credentials.
    client.setHandshakeTimeout(15);
    HTTPClient http;
    const String url = String(SERVER_BASE_URL) + (post ? "/predict" : "/");
    if (!http.begin(client, url)) return NetResult::TlsHttp;
    http.setConnectTimeout(CONNECT_TIMEOUT_MS);
    http.setTimeout(HTTP_TIMEOUT_MS);
    http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
    http.setAuthorization(API_USERNAME, API_PASSWORD);

    int code;
    if (post) {
        http.addHeader("Content-Type", "image/jpeg");
        code = http.POST(jpeg, length);
    } else {
        code = http.GET();
    }
    Serial.printf("[NET] HTTP status: %d\n", code);
    if (code < 0) Serial.println(HTTPClient::errorToString(code));
    error = mapHttp(code);
    if (error == NetResult::Ok) {
        if (http.getSize() > 256) {
            error = NetResult::BadResponse;
        } else {
            String body = http.getString();
            body.trim();
            if (body.length() > 256) error = NetResult::BadResponse;
            else if (post) {
                if (!prediction || !parsePrediction(body.c_str(), *prediction))
                    error = NetResult::BadResponse;
            } else if (body != "Paddy Doctor Server is running!") {
                error = NetResult::BadResponse;
            }
        }
    }
    http.end();
    return error;
}

NetResult sendPhoto(uint8_t* jpeg, size_t length, Prediction& p) {
    if (!jpeg || length == 0 || length > 5UL * 1024UL * 1024UL)
        return NetResult::BadResponse;
    return request(true, jpeg, length, &p);
}

NetResult testServer() { return request(false, nullptr, 0, nullptr); }

const char* networkError(NetResult e) {
    switch (e) {
        case NetResult::Config: return "CONFIG";
        case NetResult::Wifi: return "WIFI";
        case NetResult::Clock: return "CLOCK";
        case NetResult::TlsHttp: return "CONNECTION";
        case NetResult::Auth: return "AUTH";
        case NetResult::RateLimit: return "RATE_LIMIT";
        case NetResult::Server: return "SERVER";
        case NetResult::BadResponse: return "BAD_RESPONSE";
        default: return "UNKNOWN";
    }
}
