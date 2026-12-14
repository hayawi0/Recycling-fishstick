
/*
 * ESP32-CAM Waste Sorting Client
 * Board: AI-Thinker ESP32-CAM
 * Sends JPEG images to a Python Flask server.
 * my regards from hayawi
 */

#include "esp_camera.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <ESP32Servo.h>

// ================= CONFIGURATION =================

const char* ssid = "espwifi";
const char* password = "20112011";

const char* serverUrl =
    "http://192.168.100.2:5000/classify";

// ================= SERVO CONFIG =================

#define DIR_SERVO_PIN   14
#define GATE_SERVO_PIN  13

const int ANGLE_NEUTRAL = 90;
const int ANGLE_BIN_1   = 0;    // 1 = Red (Can)
const int ANGLE_BIN_2   = 90;   // 2 = Black (Paper)
const int ANGLE_BIN_3   = 180;  // 3 = Blue (Plastic)

const int GATE_CLOSED   = 0;
const int GATE_OPEN     = 180;

Servo dirServo;
Servo gateServo;


// ================= CAMERA PINS =================

#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27

#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5

#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

// ================= CAMERA INITIALIZATION =================

bool setupCamera() {

    camera_config_t config = {};

    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer = LEDC_TIMER_0;

    config.pin_d0 = Y2_GPIO_NUM;
    config.pin_d1 = Y3_GPIO_NUM;
    config.pin_d2 = Y4_GPIO_NUM;
    config.pin_d3 = Y5_GPIO_NUM;
    config.pin_d4 = Y6_GPIO_NUM;
    config.pin_d5 = Y7_GPIO_NUM;
    config.pin_d6 = Y8_GPIO_NUM;
    config.pin_d7 = Y9_GPIO_NUM;

    config.pin_xclk = XCLK_GPIO_NUM;
    config.pin_pclk = PCLK_GPIO_NUM;
    config.pin_vsync = VSYNC_GPIO_NUM;
    config.pin_href = HREF_GPIO_NUM;

    config.pin_sccb_sda = SIOD_GPIO_NUM;
    config.pin_sccb_scl = SIOC_GPIO_NUM;

    config.pin_pwdn = PWDN_GPIO_NUM;
    config.pin_reset = RESET_GPIO_NUM;

    config.xclk_freq_hz = 20000000;
    config.pixel_format = PIXFORMAT_JPEG;

    if (psramFound()) {
        config.frame_size = FRAMESIZE_QVGA;
        config.jpeg_quality = 12;
        config.fb_count = 1;
    } else {
        config.frame_size = FRAMESIZE_QQVGA;
        config.jpeg_quality = 12;
        config.fb_count = 1;
    }

    esp_err_t err = esp_camera_init(&config);

    if (err != ESP_OK) {
        Serial.printf(
            "Camera initialization failed: 0x%x\n", err
        );
        return false;
    }

    Serial.println("Camera initialized successfully.");
    return true;
}

// ================= SERVO CONTROL =================

void setupServos() {
    ESP32PWM::allocateTimer(0);
    ESP32PWM::allocateTimer(1);
    ESP32PWM::allocateTimer(2);
    ESP32PWM::allocateTimer(3);

    dirServo.setPeriodHertz(50);
    gateServo.setPeriodHertz(50);

    dirServo.attach(DIR_SERVO_PIN, 500, 2400);
    gateServo.attach(GATE_SERVO_PIN, 500, 2400);

    gateServo.write(GATE_CLOSED);
    dirServo.write(ANGLE_NEUTRAL);
    delay(500);
}

int getBinAngle(int code) {
    switch (code) {
        case 1:  return ANGLE_BIN_1;
        case 2:  return ANGLE_BIN_2;
        case 3:  return ANGLE_BIN_3;
        default: return ANGLE_NEUTRAL;
    }
}

void sortToBin(int code) {
    int targetAngle = getBinAngle(code);

    dirServo.write(targetAngle);
    delay(450);

    gateServo.write(GATE_OPEN);
    delay(900);

    gateServo.write(GATE_CLOSED);
    delay(400);

    dirServo.write(ANGLE_NEUTRAL);
    delay(300);
}

// ================= WIFI INITIALIZATION =================

void setupWiFi() {

    WiFi.begin(ssid, password);

    Serial.print("Connecting to Wi-Fi");

    unsigned long startAttempt = millis();

    while (WiFi.status() != WL_CONNECTED &&
           millis() - startAttempt < 20000) {

        delay(500);
        Serial.print(".");
    }

    if (WiFi.status() == WL_CONNECTED) {

        Serial.println("\nWi-Fi connected.");
        Serial.print("ESP32 IP: ");
        Serial.println(WiFi.localIP());

    } else {

        Serial.println("\nWi-Fi connection failed.");
        Serial.println("Will retry automatically.");
    }
}

// ================= SETUP =================

void setup() {

    Serial.begin(115200);
    delay(1000);

    Serial.println("\nWaste Sorting System Starting...");
    setupServos(); 
    if (!setupCamera()) {
        Serial.println("Camera unavailable. Halting.");
        while (true) {
            delay(1000);
        }
    }

    setupWiFi();
}

// ================= MAIN LOOP =================

void loop() {

    // Check Wi-Fi connection

    if (WiFi.status() != WL_CONNECTED) {

        static unsigned long lastReconnectAttempt = 0;

        if (millis() - lastReconnectAttempt >= 5000) {

            Serial.println("Wi-Fi disconnected. Reconnecting...");

            WiFi.reconnect();
            lastReconnectAttempt = millis();
        }

        delay(1000);
        return;
    }

    // Capture camera frame

    camera_fb_t* fb = esp_camera_fb_get();

    if (!fb) {

        Serial.println("Camera capture failed.");

        delay(1000);
        return;
    }

    // Send image to Python server

    HTTPClient http;

    http.setTimeout(10000);

    if (!http.begin(serverUrl)) {

        Serial.println("HTTP initialization failed.");

        esp_camera_fb_return(fb);
        delay(2000);
        return;
    }

    http.addHeader("Content-Type", "image/jpeg");

    int httpResponseCode = http.POST(fb->buf, fb->len);

    if (httpResponseCode == HTTP_CODE_OK) {

        String response = http.getString();
        response.trim();

        if (response == "0" ||
            response == "1" ||
            response == "2" ||
            response == "3") {

            int classificationCode = response.toInt();

            Serial.print("Classification Result: ");
            Serial.println(classificationCode);

            switch (classificationCode) {

                case 1:
                    Serial.println("-> Target: CAN (Red detected)");
                    sortToBin(1);
                    break;

                case 2:
                    Serial.println("-> Target: PAPER (black detected)");
                    sortToBin(2);
                    break;

                case 3:
                    Serial.println("-> Target: PLASTIC (Blue detected)");
                    sortToBin(3);
                    break;

                case 0:
                    Serial.println("-> Status: No target detected");
                    gateServo.write(GATE_CLOSED);
                    dirServo.write(ANGLE_NEUTRAL);
                    break;
            }

        } else {

            Serial.print("Invalid server response: ");
            Serial.println(response);
        }

    } else {

        Serial.printf(
            "HTTP Error: %s\n",
            http.errorToString(httpResponseCode).c_str()
        );
    }

    // Release resources

    http.end();
    esp_camera_fb_return(fb);

    // Wait for not lag

    delay(2000);
}
