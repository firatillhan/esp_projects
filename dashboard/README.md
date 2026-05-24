# English

# ESP8266 IoT Dashboard

A personal IoT dashboard built by combining an unused iPad mini 1 and an ESP8266.

## Why iPad mini 1?

I had an iPad mini 1 sitting unused at home. Stuck on iOS 9.3.5, it had become unusable — App Store wouldn't load, YouTube didn't work, modern websites were broken. Instead of selling it, I decided to put it to use.

The only problem was Safari's lack of modern HTTPS support. The ESP8266 solved this — it handles all API requests and serves plain HTTP HTML to the iPad. The iPad does nothing but display the screen.

Any unused tablet or phone can be repurposed the same way.

## What It Does

The ESP8266 fetches data from various APIs and serves it through its own web server. You connect to the IP address from iPad Safari to view the data. All processing happens on the ESP side — the iPad is just a screen.

## Features

- **Clock & Date** — fetched via NTP (UTC+3)
- **Calendar** — monthly view, add notes to days (localStorage)
- **Weather** — OpenWeatherMap API, İnegöl/Bursa
- **Currency & Gold** — Binance API (USD/TRY), KuCoin API (XAU gram/quarter)
- **Prayer Times** — Diyanet API, active time highlighted

## Hardware

- ESP8266 NodeMCU
- 0.96" SSD1306 OLED display
- iPad mini 1 (iOS 9.3.5)

### OLED Display

The OLED shows:
- Current time and date
- Connected IP address

The OLED is optional. If your ESP8266 doesn't have one, simply remove the `#include <Adafruit_GFX.h>`, `#include <Adafruit_SSD1306.h>` lines and the `showIP()` function.

## Setup

### Required Libraries (Arduino IDE)

- ESP8266 board package
- NTPClient by Fabrice Weinberg
- ArduinoJson
- Adafruit SSD1306

### Configuration

Edit the following lines in `ESP8266_dashboard.ino`:

```cpp
const char* ssid = "wifi-name";
const char* password = "wifi-password";
const char* weatherApiKey = "openweathermap-api-key";
```

To change the prayer times district, update the district code (default: İnegöl = 9551):

```cpp
String url = "https://ezanvakti.emushaf.net/vakitler/9551";
```

## Architecture

```
[Binance API]  ──┐
[KuCoin API]   ──┤
[OpenWeather]  ──┼──► ESP8266 (web server) ──► iPad Safari
[Diyanet API]  ──┤
[NTP]          ──┘
```

ESP updates currency every 30 seconds, weather every 10 minutes, and prayer times every 6 hours.

## APIs

| Service | API | Usage | Limit |
|---------|-----|-------|-------|
| USD/TRY | Binance | Direct price feed | Free, no key needed |
| Gold (XAU/USD) | KuCoin | Gram & quarter calculation | Free, no key needed |
| Weather | OpenWeatherMap | Temperature, humidity, condition | Free, 1000 req/day |
| Prayer Times | Diyanet (emushaf) | District-based times | Free, no key needed |
| Clock | NTP (pool.ntp.org) | UTC+3 | Free |

> Gram gold = (XAU/USD × USD/TRY) ÷ 31.1035
> Quarter gold = Gram gold × 1.7517



#Turkish

# ESP8266 IoT Dashboard

Kullanılmayan bir iPad mini 1'i ve bir ESP8266'yı birleştirerek yapılan kişisel IoT dashboard projesi.

## Neden iPad mini 1?

Evde boş duran bir iPad mini 1 vardı. iOS 9.3.5'te takılı kaldığı için kullanılamaz hale gelmişti — App Store'a girmiyor, YouTube açılmıyor, modern siteler çalışmıyor. Satmak yerine değerlendirmeye karar verdim.

Tek sorun Safari'nin modern HTTPS bağlantılarını desteklememesiydi. ESP8266 bu sorunu çözdü — tüm API isteklerini ESP yapıyor, iPad'e sadece düz HTTP üzerinden HTML gönderiyor. iPad ekrandan başka bir şey yapmıyor.

Elinizde kullanılmayan herhangi bir tablet veya telefon varsa aynı mantıkla değerlendirilebilir.

## Ne Yapıyor?

ESP8266 çeşitli API'lerden veri çekiyor ve kendi web server'ı üzerinden sunuyor. iPad Safari'den IP adresine bağlanarak verileri görüntülüyorsunuz. Tüm işlemler ESP tarafında yapılıyor, iPad sadece ekran görevi görüyor.

## Özellikler

- **Saat & Tarih** — NTP üzerinden çekiliyor (UTC+3)
- **Takvim** — Aylık görünüm, günlere not ekleme (localStorage)
- **Hava Durumu** — OpenWeatherMap API, İnegöl/Bursa
- **Döviz & Altın** — Binance API (USD/TRY), KuCoin API (XAU gram/çeyrek)
- **Namaz Vakitleri** — Diyanet API, aktif vakit vurgulu

## Donanım

- ESP8266 NodeMCU
- 0.96" SSD1306 OLED ekran
- iPad mini 1 (iOS 9.3.5)

### OLED Ekran

OLED ekranda şunlar gösteriliyor:
- Saat ve tarih
- Bağlı olduğu IP adresi

OLED kullanmak zorunda değilsiniz. Eğer ESP'nizde OLED yoksa `#include <Adafruit_GFX.h>`, `#include <Adafruit_SSD1306.h>` satırlarını ve `showIP()` fonksiyonunu kaldırmanız yeterli.

## Kurulum

### Gerekli Kütüphaneler (Arduino IDE)

- ESP8266 board paketi
- NTPClient by Fabrice Weinberg
- ArduinoJson
- Adafruit SSD1306

### Konfigürasyon

`ESP8266_dashboard.ino` dosyasında şu satırları düzenleyin:

```cpp
const char* ssid = "wifi-adi";
const char* password = "wifi-sifresi";
const char* weatherApiKey = "openweathermap-api-key";
```

Namaz vakitleri için ilçe kodunu değiştirin (varsayılan: İnegöl = 9551):

```cpp
String url = "https://ezanvakti.emushaf.net/vakitler/9551";
```

## Mimari

```
[Binance API] ──┐
[KuCoin API]  ──┤
[OpenWeather] ──┼──► ESP8266 (web server) ──► iPad Safari
[Diyanet API] ──┤
[NTP]         ──┘
```

ESP her 30 saniyede döviz, 10 dakikada hava, 6 saatte namaz vakitlerini güncelliyor.

## API'ler

| Servis | API | Kullanım | Limit |
|--------|-----|----------|-------|
| USD/TRY kuru | Binance | Doğrudan fiyat | Ücretsiz, key gerekmez |
| Ons Altın (XAU/USD) | KuCoin | Gram ve çeyrek hesabı için | Ücretsiz, key gerekmez |
| Hava Durumu | OpenWeatherMap | Sıcaklık, nem, durum | Ücretsiz, günde 1000 istek |
| Namaz Vakitleri | Diyanet (emushaf) | İlçe bazlı vakitler | Ücretsiz, key gerekmez |
| Saat | NTP (pool.ntp.org) | UTC+3 | Ücretsiz |

> Gram altın = (XAU/USD × USD/TRY) ÷ 31.1035
> Çeyrek altın = Gram altın × 1.7517
