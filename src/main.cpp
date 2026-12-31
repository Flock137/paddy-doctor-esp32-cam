#include <Arduino.h>
#include <cstring>
#include "config.h"
#include "camera.h"
#include "network.h"
#include "protocol.h"

static bool cameraReady = false;

struct LineBuffer {
    char text[40] = {};
    size_t used = 0;
    bool overflow = false;
};
static LineBuffer usbLine, tivaLine;

static void errorLine(Stream& reply, const char* error) {
    reply.print("ERROR,");
    reply.println(error);
}

static void executeCommand(Stream& reply, const char* command) {
    if (std::strcmp(command, "PING") == 0) {
        reply.println("PONG");
        return;
    }
    if (std::strcmp(command, "HEALTH") == 0) {
        reply.println("BUSY");
        NetResult e = testServer();
        if (e == NetResult::Ok) reply.println("OK,SERVER");
        else errorLine(reply, networkError(e));
        return;
    }
    if (std::strcmp(command, "CAPTURE") != 0) {
        errorLine(reply, "COMMAND");
        return;
    }
    reply.println("BUSY");
    if (!cameraReady) {
        errorLine(reply, "CAMERA");
        return;
    }
    // Do not capture until Wi-Fi and the TLS clock are ready.
    NetResult e;
    if (!prepareNetwork(e)) {
        errorLine(reply, networkError(e));
        return;
    }
    camera_fb_t* fb = freshPhoto();
    if (!fb) {
        errorLine(reply, "CAMERA");
        return;
    }
    if (fb->format != PIXFORMAT_JPEG || fb->len == 0) {
        esp_camera_fb_return(fb);
        errorLine(reply, "CAMERA");
        return;
    }
    Serial.printf("[CAM] JPEG: %ux%u, %u bytes\n",
                  static_cast<unsigned>(fb->width), static_cast<unsigned>(fb->height),
                  static_cast<unsigned>(fb->len));
    Prediction p;
    e = sendPhoto(fb->buf, fb->len, p);
    esp_camera_fb_return(fb); // Always release the buffer after upload.
    if (e != NetResult::Ok) {
        errorLine(reply, networkError(e));
        return;
    }
    reply.print("RESULT,");
    reply.print(p.classId);
    reply.print(',');
    reply.println(p.confidence);
    Serial.printf("[AI] %s, %d%% model confidence\n", diseaseName(p.classId), p.confidence);
}

static void pollCommands(Stream& port, LineBuffer& line) {
    while (port.available()) {
        const int c = port.read();
        if (c < 0) break;
        if (c == '\r' || c == '\n') {
            if (line.overflow) errorLine(port, "COMMAND_TOO_LONG");
            else if (line.used) {
                line.text[line.used] = '\0';
                executeCommand(port, line.text);
            }
            line.used = 0;
            line.overflow = false;
        } else if (!line.overflow) {
            if (line.used < sizeof(line.text) - 1)
                line.text[line.used++] = static_cast<char>(c);
            else line.overflow = true;
        }
    }
}

void setup() {
    Serial.begin(DEBUG_BAUD_RATE);
    if (ENABLE_TIVA_UART) Serial2.begin(TIVA_BAUD_RATE, SERIAL_8N1, TIVA_RX_PIN, TIVA_TX_PIN);
    delay(500);
    Serial.println("[PADDY] Starting");
    cameraReady = initCamera();
    // Camera failure doesn't prevent independently testing HTTPS via HEALTH.
    Serial.println("[PADDY] Commands: PING, HEALTH, CAPTURE");
    if (ENABLE_TIVA_UART) Serial2.println(cameraReady ? "READY" : "ERROR,CAMERA");
    Serial.println(cameraReady ? "READY" : "ERROR,CAMERA");
}

void loop() {
    pollCommands(Serial, usbLine);
    if (ENABLE_TIVA_UART) pollCommands(Serial2, tivaLine);
    delay(5);
}
