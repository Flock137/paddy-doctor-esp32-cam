#pragma once
#include <esp_camera.h>
bool initCamera();
camera_fb_t* freshPhoto();
