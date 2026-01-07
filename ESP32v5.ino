#include <RoneyCheng-project-1_inferencing.h>
#include <HardwareSerial.h>
#include <Wire.h>
#include <MPU6050.h>
#include <math.h>
#include <Arduino.h> 
// Constants
#define FEATURE_COUNT 4
#define GPS_SEND_INTERVAL 60000  // 1 minutes
// Globals Variable
MPU6050 mpu;
HardwareSerial SerialUART(1);
HardwareSerial sim(2); 
static float features[FEATURE_COUNT] = {}; 
float fall, stationary, walking;
char incoming;
unsigned long lastGpsTime = 0; 
bool reset_received = false;
bool override_pressed = false; 
bool fall_condition = false;
bool emergency_received = false;
float latitude = 0.0; 
float longitude = 0.0;  
String phoneNumber = "+65"; // phone number
// Function Prototypes
int raw_feature_get_data(size_t offset, size_t length, float *out_ptr);
int print_inference_result(ei_impulse_result_t result);
void send_noti(String message);
void send_gps(void);
void callEmergency(void);
void sendSMS(String number, String message); 
void sendAT(String cmd, String expected); 
void getCellLocation(void); 
void makeCall(String number); 
int raw_feature_get_data(size_t offset, size_t length, float *out_ptr) {
    memcpy(out_ptr, features + offset, length * sizeof(float));
    return 0;
}
void getCellLocation() {
  sim.println("AT+CLBS=1,1");
  long timeout = millis() + 5000;
  String response = "";

  while (millis() < timeout) {
    while (sim.available()) {
      response += char(sim.read());
    }

    if (response.indexOf("+CLBS:") != -1) {
      Serial.println("<< " + response);

      // Extract string after "+CLBS: "
      int startIdx = response.indexOf("+CLBS:") + 7;
      int endIdx = response.indexOf("\r", startIdx);
      String clbsData = response.substring(startIdx, endIdx);  

      // Parse the fields
      int firstComma = clbsData.indexOf(',');
      int secondComma = clbsData.indexOf(',', firstComma + 1);
      int thirdComma = clbsData.indexOf(',', secondComma + 1);

      if (firstComma != -1 && secondComma != -1 && thirdComma != -1) {
        String latStr = clbsData.substring(firstComma + 1, secondComma);
        String lonStr = clbsData.substring(secondComma + 1, thirdComma);

        latitude = latStr.toFloat();
        longitude = lonStr.toFloat();

        Serial.println(" Latitude: " + String(latitude, 6));
        Serial.println(" Longitude: " + String(longitude, 6));
      } else {
        Serial.println("Failed to parse CLBS data.");
      }
      return;
    }
  }
  Serial.println(" No CLBS response or timeout.");
}
int print_inference_result(ei_impulse_result_t result) {
    fall = result.classification[0].value;
    stationary = result.classification[1].value;
    walking = result.classification[2].value;

    ei_printf("Fall: %.2f, Stationary: %.2f, Walk: %.2f\n", fall, stationary, walking);
    delay(700); // ** important, too fast inferencing rate could affect the MPU6050 sampling rate. 
    
    if (fall > walking && fall > stationary && fall>0.9) return 1;
    if (walking > fall && walking > stationary) return 2;
    return 3; // stationary
}
void sendSMS(String phoneNumber, String message) {
    Serial.println("Initializing A7670G....  "); 
    sendAT("AT","OK"); 
    sendAT("AT+CMGF=1","OK"); // SMS text mode. 
    getCellLocation(); 
    String mapsLink = "https://maps.google.com/?q=" + String(latitude, 6) + "," + String(longitude, 6);
    Serial.println("Sending SMS to " + phoneNumber);
    Serial.println("Link: " + mapsLink);
    sim.println("AT+CMGF=1");  // SMS Text mode
    delay(1000);

    sim.print("AT+CMGS=\"" + phoneNumber + "\"\r");
    delay(1000);

    sim.print(message + "\n");
    sim.print(mapsLink);
    delay(500);

    sim.write(26);  // Ctrl+Z
    delay(5000);    // Give it time to send

    Serial.println("SMS sent.");
}
void makeCall(String number) {
  Serial.println(" Dialing: " + number);

  sim.print("ATD" + number + ";\r");  // Make voice call (semicolon is important)
  delay(10000);  // ⏱️ Wait 10 seconds for the call

  Serial.println(" Hanging up...");
  sim.println("ATH");  // Hang up the call
  delay(1000);
}
void callEmergency() {
    sendAT("AT", "OK");
    sendAT("ATE0", "OK");         // Turn off echo
    sendAT("AT+COLP=1", "OK");    // Enable call progress info
    sendAT("AT+CLIP=1", "OK");    // Enable incoming caller ID
    makeCall(phoneNumber);
}
void IRAM_ATTR onUARTData(){
    while(SerialUART.available()){ 
        incoming = SerialUART.read(); 
        if(incoming == 'M'){
            override_pressed = true; 
            Serial.println("Override Signal is received. "); 
        }
        else if(incoming == 'R'){
            reset_received = true;  
            Serial.println("Reset signal received. "); 
        }
        else if(incoming == 'E'){
            emergency_received = true; 
            Serial.println("Emergency signal received. "); 
        }
    }
}
void sendAT(String cmd, String expected) {
  sim.println(cmd);
  Serial.println(">> " + cmd);
  long timeout = millis() + 5000;
  String response = "";

  while (millis() < timeout) {
    while (sim.available()) {
      response += char(sim.read());
    }
    if (response.indexOf(expected) != -1) {
      Serial.println("<< " + response);
      break;
    }
  }
  delay(1000);
}
void setup() {
    Serial.begin(115200);
    Wire.begin(21, 20); //i2c
    SerialUART.begin(9600, SERIAL_8N1, 18, 17); // ESP32 UART COMMUNICATION rx,tx
    sim.begin(115200,SERIAL_8N1,15,16); // GSM MODULE UART COMMUNICATION 
    Serial.println("Initializing MPU6050...");
    SerialUART.onReceive(onUARTData,true); 
    mpu.initialize();
    if (mpu.testConnection()) {
        Serial.println("MPU6050 connection successful");
    } else {
        Serial.println("MPU6050 connection failed");
    }
}
void loop() {
    // 1. Data collection and classification loop
    while (fall_condition == false) {
        int16_t ax_raw, ay_raw, az_raw, gx_raw, gy_raw, gz_raw;
        mpu.getMotion6(&ax_raw, &ay_raw, &az_raw, &gx_raw, &gy_raw, &gz_raw);

        float ax = ax_raw / 16384.0;
        float ay = ay_raw / 16384.0;
        float az = az_raw / 16384.0;
        float gx = gx_raw / 131.0;
        float gy = gy_raw / 131.0;
        float gz = gz_raw / 131.0;
        float acc_magnitude = sqrt(ax * ax + ay * ay + az * az);

        features[0] = acc_magnitude;
        features[1] = gx;
        features[2] = gy;
        features[3] = gz;

        ei_impulse_result_t result = {0};
        signal_t features_signal;
        features_signal.total_length = FEATURE_COUNT;
        features_signal.get_data = &raw_feature_get_data;


        if (run_classifier(&features_signal, &result, false) != EI_IMPULSE_OK) {
            ei_printf("Error running classifier.\n");
            continue;
        }
        // auto mode 
        if (print_inference_result(result) == 1) {
            SerialUART.write('F');
            Serial.println("Sent: F (Fall Detected)");
            // Wait for reset command for a short period
            unsigned long startMillis = millis();
            unsigned long waitDuration = 60000;  
            //maybe exit earlier 
            while (true) {
                // Check for UART input
                if (reset_received == true) { 
                    break; // while(true)
                }
                if(override_pressed == true){
                    break;  // while(true)
                }
                // Check for timeout
                if ((millis() - startMillis) >= waitDuration) {
                    Serial.println("Timeout reached. No reset received.");
                    fall_condition = true; // 
                    break;  // while(true)
                }
                delay(100); // for better receiving from UART 
            }    
        }
        // Proceed to next level only if the timeout is reached, 
        // this override button => override_pressed = true, fall_condition = true; 
        if(override_pressed == true){
            fall_condition = true; 
            unsigned long overrideStartTime = millis();
            unsigned long overrideWaitDuration = 15000; 
            
            while(true){
                if(reset_received == true){
                    Serial.println("Reset received - cancelling override");
                    override_pressed = false; 
                    fall_condition = false; 
                    break; // Exit override wait loop
                }
                // Timeout - proceed with emergency
                if ((millis() - overrideStartTime) >= overrideWaitDuration) {
                    Serial.println("Override timeout - proceeding to emergency");
                    fall_condition = true;
                    break; // Exit override wait loop
                }
                delay(100); 
            }     
        }
        if(reset_received == true){ // no need to change
            fall_condition = false; 
            break; 
        }
        if(fall_condition == true){
            break; // Exit main detection loop
        }  // manual mode (interrupt-based) 
    }
    // 2. Fall condition handling
    if (fall_condition == true) {
        sendSMS(phoneNumber, "Fall has been detected. Attention Needed!!! "); 
        while(true){
            if(emergency_received == true){
                Serial.println("Is this working??"); 
                break; 
            }
            if(reset_received == true){
                fall_condition = false; 
                Serial.println("Reset Received - cancelling emergency"); 
                break;  
            }
            delay(100); 
        } 
        if(emergency_received == true){
            callEmergency(); 
            sendSMS(phoneNumber, "Emergency has been called."); 
            delay(100); 
            while(true){
                unsigned long currentMillis = millis();
                if ((currentMillis - lastGpsTime )>= GPS_SEND_INTERVAL) {
                sendSMS(phoneNumber, "My current location: "); 
                lastGpsTime = currentMillis; 
                Serial.println("1 minutes has been passed"); 
                }   
            }
        }
    }
    // Reset flags
    override_pressed = false; 
    fall_condition = false;
    reset_received = false; 
    emergency_received = false; 
    longitude = 0.0; 
    latitude = 0.0; 
}


