#include <Arduino.h>
#include "camera.h"
#include "camera_config.h"

bool initCamera() {
    camera_config_t c = {};
    c.ledc_channel = LEDC_CHANNEL_0;
    c.ledc_timer = LEDC_TIMER_0;
    c.pin_pwdn = CAM_PWDN;
    c.pin_reset = CAM_RESET;
    c.pin_xclk = CAM_XCLK;
    c.pin_sccb_sda = CAM_SDA;
    c.pin_sccb_scl = CAM_SCL;
    c.pin_d0 = CAM_D0;
    c.pin_d1 = CAM_D1;
    c.pin_d2 = CAM_D2;
    c.pin_d3 = CAM_D3;
    c.pin_d4 = CAM_D4;
    c.pin_d5 = CAM_D5;
    c.pin_d6 = CAM_D6;
    c.pin_d7 = CAM_D7;
    c.pin_vsync = CAM_VSYNC;
    c.pin_href = CAM_HREF;
    c.pin_pclk = CAM_PCLK;
    c.xclk_freq_hz = 20000000;
    c.pixel_format = PIXFORMAT_JPEG;
    const bool hasPsram = psramFound();
    c.frame_size = hasPsram ? FRAMESIZE_VGA : FRAMESIZE_QVGA;
    c.jpeg_quality = 12;
    c.fb_count = 1;
    c.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
    c.fb_location = hasPsram ? CAMERA_FB_IN_PSRAM : CAMERA_FB_IN_DRAM;

    const esp_err_t err = esp_camera_init(&c);
    if (err != ESP_OK) {
        Serial.printf("[CAM] Init failed: 0x%x\n", static_cast<unsigned>(err));
        return false;
    }
    Serial.printf("[CAM] Ready. PSRAM: %s\n", hasPsram ? "yes" : "no");
    if (sensor_t* sensor = esp_camera_sensor_get()) {
        Serial.printf("[CAM] Sensor PID: 0x%x\n", sensor->id.PID);
        // Change orientation here only if the actual image is upside down.
    }
    return true;
}

camera_fb_t* freshPhoto() {
    // With a single frame buffer the first queued frame may be old.
    camera_fb_t* old = esp_camera_fb_get();
    if (!old) return nullptr;
    esp_camera_fb_return(old);
    delay(100);
    return esp_camera_fb_get();
}
