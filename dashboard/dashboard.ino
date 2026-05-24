#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>
#include <WiFiUdp.h>
#include <NTPClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ArduinoJson.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

const char* ssid = "wifi-adi";
const char* password = "wifi-sifresi";
const char* weatherApiKey = "openweathermap-api-key";

WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", 10800, 60000);

String currentTime = "--:--";
String currentDate = "--.--.----";
int currentDay = 0;
int currentMonth = 0;
int currentYear = 0;

String prayerTimes[6];
String prayerNames[] = {"Imsak", "Gunes", "Ogle", "Ikindi", "Aksam", "Yatsi"};

float usdTry = 0;
float xauUsd = 0;
float gramAltin = 0;
float ceyrekAltin = 0;

float weatherTemp = 0;
int weatherHumidity = 0;
String weatherDesc = "--";

unsigned long lastWeatherUpdate = 0;

void fetchWeather() {
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
String url = "https://api.openweathermap.org/data/2.5/weather?q=Inegol,TR&appid=" + String(weatherApiKey) + "&units=metric&lang=tr";
  http.begin(client, url);
  if (http.GET() == 200) {
    StaticJsonDocument<1024> doc;
    deserializeJson(doc, http.getString());
    weatherTemp = doc["main"]["temp"].as<float>();
    weatherHumidity = doc["main"]["humidity"].as<int>();
    weatherDesc = doc["weather"][0]["description"].as<String>();
    weatherDesc.setCharAt(0, toupper(weatherDesc.charAt(0)));
  }
  http.end();
}
unsigned long lastOledUpdate = 0;
unsigned long lastPrayerUpdate = 0;
unsigned long lastForexUpdate = 0;

ESP8266WebServer server(80);

String pad2(int n) {
  return n < 10 ? "0" + String(n) : String(n);
}

void updateDateTime() {
  timeClient.update();
  unsigned long epoch = timeClient.getEpochTime();
  int h = (epoch % 86400L) / 3600;
  int m = (epoch % 3600) / 60;
  currentTime = pad2(h) + ":" + pad2(m);
  unsigned long days = epoch / 86400L;
  int year = 1970;
  while (true) {
    int diy = ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0) ? 366 : 365;
    if (days < (unsigned long)diy) break;
    days -= diy;
    year++;
  }
  int md[] = {31,28,31,30,31,30,31,31,30,31,30,31};
  if ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0) md[1] = 29;
  int month = 0;
  while (days >= (unsigned long)md[month]) { days -= md[month]; month++; }
  currentDay = days + 1;
  currentMonth = month + 1;
  currentYear = year;
  currentDate = pad2(currentDay) + "." + pad2(currentMonth) + "." + String(currentYear);
}

int timeToMinutes(String t) {
  if (t.length() < 5) return -1;
  return t.substring(0, 2).toInt() * 60 + t.substring(3, 5).toInt();
}

int getActivePrayer() {
  if (currentTime == "--:--") return -1;
  int now = timeToMinutes(currentTime);
  if (now < 240) return 5;
  int active = -1;
  for (int i = 0; i < 6; i++) {
    int pt = timeToMinutes(prayerTimes[i]);
    if (pt >= 0 && now >= pt) active = i;
  }
  return active;
}

float fetchSinglePrice(const char* symbol) {
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  String url = "https://api.binance.com/api/v3/ticker/price?symbol=" + String(symbol);
  http.begin(client, url);
  float price = 0;
  if (http.GET() == 200) {
    StaticJsonDocument<256> doc;
    deserializeJson(doc, http.getString());
    price = doc["price"].as<float>();
  }
  http.end();
  delay(200);
  return price;
}

float fetchXauPrice() {
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  String url = "https://api.kucoin.com/api/v1/market/stats?symbol=XAUM-USDT";
  http.begin(client, url);
  float price = 0;
  if (http.GET() == 200) {
    StaticJsonDocument<512> doc;
    deserializeJson(doc, http.getString());
    if (!doc["data"].isNull()) {
      price = doc["data"]["last"].as<float>();
    }
  }
  http.end();
  delay(200);
  return price;
}

void fetchForex() {
  usdTry = fetchSinglePrice("USDTTRY");
  xauUsd = fetchXauPrice();
  if (usdTry > 0 && xauUsd > 0) {
    float xauTry = xauUsd * usdTry;
    gramAltin = xauTry / 31.1035f;
    ceyrekAltin = gramAltin * 1.7517f;
  }
}

void fetchPrayer() {
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  String url = "https://ezanvakti.emushaf.net/vakitler/9551";
  http.begin(client, url);
  if (http.GET() == 200) {
    DynamicJsonDocument doc(4096);
    deserializeJson(doc, http.getString());
    JsonObject today = doc[0];
    prayerTimes[0] = today["Imsak"].as<String>();
    prayerTimes[1] = today["Gunes"].as<String>();
    prayerTimes[2] = today["Ogle"].as<String>();
    prayerTimes[3] = today["Ikindi"].as<String>();
    prayerTimes[4] = today["Aksam"].as<String>();
    prayerTimes[5] = today["Yatsi"].as<String>();
  }
  http.end();
}

void showIP() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Takvim");
  display.setCursor(0, 16);
  display.println(currentTime + " " + currentDate);
  display.setCursor(0, 36);
  display.println("IP:");
  display.setCursor(0, 48);
  display.println(WiFi.localIP().toString());
  display.display();
}

void sc(String s) { server.sendContent(s); }

void handleRoot() {
  updateDateTime();
  int activePrayer = getActivePrayer();

  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html", "");

  sc(F("<!DOCTYPE html><html><head>"
    "<meta charset='UTF-8'>"
    "<meta name='viewport' content='width=device-width,initial-scale=1.0,user-scalable=no'>"
    "<meta name='apple-mobile-web-app-capable' content='yes'>"
    "<meta name='apple-mobile-web-app-status-bar-style' content='black'>"
    "<title>Takvim</title><style>"
    "*{margin:0;padding:0;box-sizing:border-box;}"
    "html,body{min-height:100%;background:#060606;color:#fff;font-family:'Courier New',monospace;}"
    "body{padding:12px;}"
    ".clock{text-align:center;padding:16px 0 18px;border-bottom:1px solid #111;margin-bottom:16px;}"
    ".clock-time{font-size:64px;font-weight:bold;color:#fff;line-height:1;letter-spacing:3px;}"
    ".clock-date{font-size:10px;letter-spacing:5px;color:#333;margin-top:6px;}"
    ".cal-wrap{background:#0a0a0a;border:1px solid #1a1a1a;border-radius:4px;padding:14px;margin-bottom:12px;}"
    ".cal-header{display:-webkit-box;display:-webkit-flex;display:flex;-webkit-box-align:center;-webkit-align-items:center;align-items:center;-webkit-box-pack:justify;-webkit-justify-content:space-between;justify-content:space-between;margin-bottom:14px;}"
    ".cal-title{font-size:16px;letter-spacing:3px;color:#fff;}"
    ".cal-nav{background:none;border:1px solid #1a1a1a;color:#555;font-size:18px;width:36px;height:36px;cursor:pointer;border-radius:3px;}"
    ".cal-table{width:100%;border-collapse:collapse;}"
    ".cal-table td,.cal-table th{width:14.28%;text-align:center;padding:0;}"
    ".cal-day-name{font-size:8px;letter-spacing:1px;color:#2a2a2a;padding:4px 0;}"
    ".cal-day{padding:8px 2px;font-size:13px;color:#444;border-radius:3px;cursor:pointer;border:1px solid transparent;display:block;}"
    ".cal-day.today{color:#22ccaa;border-color:#22ccaa;font-weight:bold;}"
    ".cal-day.has-note{background:#111;color:#888;}"
    ".cal-day.has-note.today{color:#22ccaa;}"
    ".cal-day.other-month{color:#1a1a1a;cursor:default;}"
    ".note-dot{width:4px;height:4px;background:#22ccaa;border-radius:50%;margin:2px auto 0;}"
    ".hava-wrap{background:#0a0a0a;border:1px solid #1a1a1a;border-radius:4px;overflow:hidden;margin-bottom:12px;}"
    ".hava-header{display:-webkit-box;display:-webkit-flex;display:flex;-webkit-box-pack:justify;-webkit-justify-content:space-between;justify-content:space-between;-webkit-box-align:center;-webkit-align-items:center;align-items:center;padding:13px 14px;cursor:pointer;}"
    ".hava-title{font-size:16px;letter-spacing:4px;color:#4488ff;}"
    ".hava-arrow{font-size:16px;color:#333;}"
    ".hava-row{display:-webkit-box;display:-webkit-flex;display:flex;-webkit-box-pack:justify;-webkit-justify-content:space-between;justify-content:space-between;-webkit-box-align:center;-webkit-align-items:center;align-items:center;padding:10px 14px;border-top:1px solid #0f0f0f;}"
    ".hava-name{font-size:14px;color:#555;}"
    ".hava-value{font-size:20px;font-weight:bold;color:#4488ff;}"
    ".doviz-wrap{background:#0a0a0a;border:1px solid #1a1a1a;border-radius:4px;overflow:hidden;margin-bottom:12px;}"
    ".doviz-header{display:-webkit-box;display:-webkit-flex;display:flex;-webkit-box-pack:justify;-webkit-justify-content:space-between;justify-content:space-between;-webkit-box-align:center;-webkit-align-items:center;align-items:center;padding:13px 14px;cursor:pointer;}"
    ".doviz-title{font-size:16px;letter-spacing:4px;color:#00ff88;}"
    ".doviz-arrow{font-size:16px;color:#333;}"
    ".doviz-row{display:-webkit-box;display:-webkit-flex;display:flex;-webkit-box-pack:justify;-webkit-justify-content:space-between;justify-content:space-between;-webkit-box-align:center;-webkit-align-items:center;align-items:center;padding:10px 14px;border-top:1px solid #0f0f0f;}"
    ".doviz-name{font-size:14px;color:#555;}"
    ".doviz-value{font-size:20px;font-weight:bold;color:#00ff88;}"
    ".doviz-gold{color:#ffd700;}"
    ".namaz-wrap{background:#0a0a0a;border:1px solid #1a1a1a;border-radius:4px;overflow:hidden;margin-bottom:12px;}"
    ".namaz-header{display:-webkit-box;display:-webkit-flex;display:flex;-webkit-box-pack:justify;-webkit-justify-content:space-between;justify-content:space-between;-webkit-box-align:center;-webkit-align-items:center;align-items:center;padding:13px 14px;cursor:pointer;}"
    ".namaz-title{font-size:16px;letter-spacing:4px;color:#22ccaa;}"
    ".namaz-arrow{font-size:16px;color:#333;}"
    ".namaz-row{display:-webkit-box;display:-webkit-flex;display:flex;-webkit-box-pack:justify;-webkit-justify-content:space-between;justify-content:space-between;-webkit-box-align:center;-webkit-align-items:center;align-items:center;padding:10px 14px;border-top:1px solid #0f0f0f;position:relative;}"
    ".namaz-row::before{content:'';position:absolute;left:0;top:0;bottom:0;width:2px;background:#aa66ff;opacity:0;}"
    ".namaz-row.active{background:#0f0f0f;}"
    ".namaz-row.active::before{opacity:1;}"
    ".namaz-name{font-size:14px;color:#555;}"
    ".namaz-row.active .namaz-name{color:#fff;}"
    ".namaz-time{font-size:20px;font-weight:bold;color:#aa66ff;}"
    ".namaz-row.active .namaz-time{font-size:24px;}"
    ".modal{display:none;position:fixed;top:0;left:0;right:0;bottom:0;background:rgba(0,0,0,0.92);z-index:100;padding:16px;}"
    ".modal.open{display:block;}"
    ".modal-date{font-size:11px;letter-spacing:4px;color:#22ccaa;margin-bottom:16px;padding-bottom:12px;border-bottom:1px solid #1a1a1a;}"
    ".modal-ta{width:100%;background:#0a0a0a;border:1px solid #1a1a1a;color:#fff;font-family:inherit;font-size:13px;padding:12px;border-radius:3px;height:160px;resize:none;outline:none;-webkit-appearance:none;}"
    ".modal-btns{overflow:hidden;margin-top:12px;}"
    ".mbtn{width:32%;float:left;margin-right:2%;padding:12px 0;border:none;border-radius:3px;font-family:inherit;font-size:10px;letter-spacing:2px;cursor:pointer;}"
    ".mbtn:last-child{margin-right:0;}"
    ".mbtn-save{background:#22ccaa;color:#000;font-weight:bold;}"
    ".mbtn-del{background:#1a1a1a;color:#555;}"
    ".mbtn-close{background:#0d0d0d;color:#333;border:1px solid #1a1a1a;}"
    ".footer{text-align:center;font-size:8px;color:#1a1a1a;letter-spacing:3px;padding:14px 0 4px;}"
    "</style></head><body>"));

  // SAAT
  sc("<div class='clock'><div class='clock-time'>" + currentTime + "</div><div class='clock-date'>" + currentDate + "</div></div>");

  // TAKVİM
  sc(F("<div class='cal-wrap'>"
    "<div class='cal-header'>"
      "<button class='cal-nav' onclick='prevM()'>&#8249;</button>"
      "<span class='cal-title' id='cal-title'></span>"
      "<button class='cal-nav' onclick='nextM()'>&#8250;</button>"
    "</div>"
    "<table class='cal-table' id='cal-table'></table>"
  "</div>"));

  // HAVA DURUMU
  sc(F("<div class='hava-wrap'>"
    "<div class='hava-header' onclick='toggleSection(\"hava\")'>"
      "<span class='hava-title'>HAVA DURUMU | INEGOL</span>"
      "<span class='hava-arrow' id='hava-arrow'>&#8250;</span>"
    "</div>"
    "<div id='hava-body' style='display:none;'>"));
  sc("<div class='hava-row'><span class='hava-name'>" + weatherDesc + "</span><span class='hava-value'>" + String(weatherTemp, 1) + "°C</span></div>");
  sc("<div class='hava-row'><span class='hava-name'>Nem</span><span class='hava-value'>" + String(weatherHumidity) + "%</span></div>");
  sc(F("</div></div>"));

  // DÖVİZ & ALTIN
  sc(F("<div class='doviz-wrap'>"
    "<div class='doviz-header' onclick='toggleDoviz()'>"
      "<span class='doviz-title'>DOVIZ &amp; ALTIN</span>"
      "<span class='doviz-arrow' id='doviz-arrow'>&#8250;</span>"
    "</div>"
    "<div id='doviz-body' style='display:none;'>"));
  sc("<div class='doviz-row'><span class='doviz-name'>Dolar / TL</span><span class='doviz-value'>" + String(usdTry, 4) + " &#8378;</span></div>");
  sc("<div class='doviz-row'><span class='doviz-name'>Gram Altin</span><span class='doviz-value doviz-gold'>" + String(gramAltin, 0) + " &#8378;</span></div>");
  sc("<div class='doviz-row'><span class='doviz-name'>Ceyrek Altin</span><span class='doviz-value doviz-gold'>" + String(ceyrekAltin, 0) + " &#8378;</span></div>");
  sc(F("</div></div>"));

  // NAMAZ VAKİTLERİ
  sc(F("<div class='namaz-wrap'>"
    "<div class='namaz-header' onclick='toggleNamaz()'>"
      "<span class='namaz-title'>NAMAZ VAKITLERI | INEGOL</span>"
      "<span class='namaz-arrow' id='namaz-arrow'>&#8250;</span>"
    "</div>"
    "<div id='namaz-body' style='display:none;'>"));
  for (int i = 0; i < 6; i++) {
    String ac = (i == activePrayer) ? " active" : "";
    sc("<div class='namaz-row" + ac + "'><span class='namaz-name'>" + prayerNames[i] + "</span><span class='namaz-time'>" + prayerTimes[i] + "</span></div>");
  }
  sc(F("</div></div>"));

  // MODAL
  sc(F("<div class='modal' id='modal'>"
    "<div class='modal-date' id='modal-date'></div>"
    "<textarea class='modal-ta' id='modal-ta' placeholder='Not ekle...'></textarea>"
    "<div class='modal-btns'>"
      "<button class='mbtn mbtn-save' onclick='saveNote()'>KAYDET</button>"
      "<button class='mbtn mbtn-del' onclick='deleteNote()'>SIL</button>"
      "<button class='mbtn mbtn-close' onclick='closeModal()'>KAPAT</button>"
    "</div>"
  "</div>"));

  sc("<div class='footer'>ESP8266 | " + currentDate + "</div>");

  sc(F("<script>"
    "var cY=new Date().getFullYear();"
    "var cM=new Date().getMonth();"
    "var tD=new Date().getDate();"
    "var tM=new Date().getMonth();"
    "var tY=new Date().getFullYear();"
    "var sel='';"
    "var mn=['OCAK','SUBAT','MART','NISAN','MAYIS','HAZIRAN','TEMMUZ','AGUSTOS','EYLUL','EKIM','KASIM','ARALIK'];"
    "var dn=['Pzt','Sal','Car','Per','Cum','Cmt','Paz'];"
    "function renderCal(){"
      "document.getElementById('cal-title').textContent=mn[cM]+' '+cY;"
      "var fd=new Date(cY,cM,1).getDay();"
      "fd=(fd+6)%7;"
      "var dim=new Date(cY,cM+1,0).getDate();"
      "var dip=new Date(cY,cM,0).getDate();"
      "var h='<thead><tr>';"
      "dn.forEach(function(d){h+='<th><span class=\"cal-day-name\">'+d+'</span></th>';});"
      "h+='</tr></thead><tbody><tr>';"
      "var col=0;"
      "for(var i=0;i<fd;i++){"
        "h+='<td><span class=\"cal-day other-month\">'+(dip-fd+i+1)+'</span></td>';"
        "col++;"
      "}"
      "for(var d=1;d<=dim;d++){"
        "var k=cY+'-'+pad(cM+1)+'-'+pad(d);"
        "var it=(d===tD&&cM===tM&&cY===tY);"
        "var note=localStorage.getItem('n_'+k);"
        "var cls='cal-day'+(it?' today':'')+(note?' has-note':'');"
        "var dot=note?'<div class=\"note-dot\"></div>':'';"
        "h+='<td><span class=\"'+cls+'\" onclick=\"openDay(\\''+k+'\\')\">'+d+dot+'</span></td>';"
        "col++;"
        "if(col%7===0&&d<dim)h+='</tr><tr>';"
      "}"
      "while(col%7!==0){h+='<td></td>';col++;}"
      "h+='</tr></tbody>';"
      "document.getElementById('cal-table').innerHTML=h;"
    "}"
    "function pad(n){return n<10?'0'+n:String(n);}"
    "function prevM(){cM--;if(cM<0){cM=11;cY--;}renderCal();}"
    "function nextM(){cM++;if(cM>11){cM=0;cY++;}renderCal();}"
    "function openDay(k){"
      "var parts=k.split('-');"
      "sel=k;"
      "document.getElementById('modal-date').textContent=parts[2]+'.'+parts[1]+'.'+parts[0];"
      "document.getElementById('modal-ta').value=localStorage.getItem('n_'+k)||'';"
      "document.getElementById('modal').classList.add('open');"
    "}"
    "function closeModal(){"
      "document.getElementById('modal').classList.remove('open');"
      "renderCal();"
    "}"
    "function saveNote(){"
      "var n=document.getElementById('modal-ta').value.trim();"
      "if(n)localStorage.setItem('n_'+sel,n);"
      "else localStorage.removeItem('n_'+sel);"
      "closeModal();"
    "}"
    "function deleteNote(){"
      "localStorage.removeItem('n_'+sel);"
      "document.getElementById('modal-ta').value='';"
      "closeModal();"
    "}"
    "function toggleSection(id){"
      "var ids=['hava','doviz','namaz'];"
      "ids.forEach(function(s){"
        "var b=document.getElementById(s+'-body');"
        "var a=document.getElementById(s+'-arrow');"
        "if(s===id){"
          "if(b.style.display==='none'){b.style.display='block';a.style.transform='rotate(90deg)';}"
          "else{b.style.display='none';a.style.transform='';}"
        "}else{"
          "b.style.display='none';a.style.transform='';"
        "}"
      "});"
    "}"
    "function toggleDoviz(){toggleSection('doviz');}"
    "function toggleNamaz(){toggleSection('namaz');}"
    "function toggleHava(){toggleSection('hava');}"
    "renderCal();"
    "</script></body></html>"));

  server.sendContent("");
}

void setup() {
  Serial.begin(115200);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED bulunamadi!");
    for (;;);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("WiFi baglaniyor...");
  display.display();

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  timeClient.begin();
  updateDateTime();
  fetchForex();
  fetchWeather();
  fetchPrayer();

  server.on("/", handleRoot);
  server.begin();

  showIP();
  Serial.println("Web server: http://" + WiFi.localIP().toString());
}

void loop() {
  server.handleClient();
  unsigned long now = millis();
  if (now - lastOledUpdate > 10000) {
    lastOledUpdate = now;
    updateDateTime();
    showIP();
  }
  if (now - lastPrayerUpdate > 21600000) {
    lastPrayerUpdate = now;
    fetchPrayer();
  }
  if (now - lastWeatherUpdate > 600000) {
    lastWeatherUpdate = now;
    fetchWeather();
  }
  if (now - lastForexUpdate > 60000) {
    lastForexUpdate = now;
    fetchForex();
  }
}
