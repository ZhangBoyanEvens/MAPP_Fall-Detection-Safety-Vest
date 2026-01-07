# Fall Detection Safety Vest

An AI-enabled wearable system designed to improve elderly safety and support independent living through real-time fall detection and automatic emergency response.

---

## Overview
The Fall Detection Safety Vest uses microcontrollers, motion sensors, and on-device AI (TinyML) to detect falls and trigger timely alerts. It is designed to be simple, reliable, and suitable for elderly users who may not be comfortable with complex technology.

---

## Key Features
- AI-based fall detection using MPU6050 sensor data  
- On-device TinyML inference (low latency, privacy-friendly)  
- Automatic SMS and emergency call alerts  
- Manual emergency button with safety grace period  
- Adjustable buzzer and simple LCD feedback  

---

## System Components
- ESP32-S3 (AI processing, Wi-Fi)
- STM32F103RB (control and user interface)
- MPU6050 (accelerometer + gyroscope)
- GSM module (calls, SMS, location)
- LCD, keypad, buzzer, emergency/reset buttons

---

## Operating Modes
- **Automatic Fall Detection Mode**: Detects falls and escalates alerts if no response is received  
- **Urgent Emergency Mode**: User-triggered immediate assistance with cancellation window  

---

## Impact
- Enhances elderly safety and confidence  
- Reduces delayed medical response  
- Supports sustainable and smart healthcare systems  

---

## Future Improvements
- Lighter and more compact design  
- Larger training dataset for higher accuracy  
- Single-microcontroller integration  
- Additional health sensors (e.g. heart rate)

---

## Conclusion
This project demonstrates how edge AI and microcontroller systems can deliver a practical, accessible, and scalable fall detection solution aligned with smart living and sustainable healthcare goals.

