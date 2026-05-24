Mikroislemciler dersi icin yapmis oldugum ESP8266 ve Toprak Nem sensoru kullanarak topragin nemini olcen, nem degerlerini thingspeake gönderen ayrica nemin degerine gore topragi su motoru ile sulayan Arduino projesi


# ESP8266 Soil Moisture Monitor

An ESP8266-based soil moisture monitoring system that automatically controls a water pump and logs sensor data to ThingSpeak.

## Features
- Reads soil moisture via analog sensor
- Automatically activates pump when moisture drops below threshold (400)
- Sends data to ThingSpeak for remote monitoring

## Hardware
- ESP8266
- Soil moisture sensor (A0)
- Water pump / relay (D1)

## Setup
1. Enter your WiFi credentials and ThingSpeak API key in the code
2. Upload to ESP8266
3. Monitor data at thingspeak.com
