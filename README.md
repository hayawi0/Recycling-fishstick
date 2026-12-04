# Recycling-fishstick
Setup Guide
1. PC Server Setup
 * Save the Python processing script as waste_sorting_server.py.
 * Run the server:
   python waste_sorting_server.py

 * check your PC's local IPv4 address (run ipconfig on Windows or ifconfig on Mac/Linux).
2. ESP32-CAM Setup
 * Open the ESP32 client code in the Arduino IDE.
 * Update your Wi-Fi credentials and PC server IP:
   const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* serverUrl = "http://<YOUR_PC_IP>:5000/classify";

Testing Guide
 * Ensure both the PC and ESP32-CAM are connected to the same Wi-Fi network.
 * Launch server.py on your PC.
 * Power on the ESP32-CAM and open the Arduino Serial Monitor (Baud Rate: 115200).
 * Place colored items in front of the camera lens:
   * Red = Cans (Code 1)
   * White = Papers (Code 2)
   * Blue = Plastics (Code 3)
 * Check the Serial Monitor and Flask terminal to verify the incoming classification codes.
 * change function's actions according to variable chages (1,2,3,0)

 * Test the PC server first: You can test the Flask endpoint without the camera by using an HTTP testing tool (like Postman or curl) to send a test image file to http://<YOUR_PC_IP>:5000/classify.

 * ensure you download required libraries using
   ```pip install flask opencv-python numpy```

   تحياتي
