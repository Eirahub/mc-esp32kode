// Eksempel: send en kode fra ESP32 til Minecraft via Narratimo Relay Server.
//
// Bytt ut WIFI_SSID, WIFI_PASS, RELAY_URL og API_KEY. Kall sendCode("352") med de tre
// sifrene når spilleren har tastet ferdig. Funksjonen legger til 1 foran, slik datapakken
// venter, og sender {"data":{"code":"1352"}}. 1 foran gjør at koder med null først (052)
// også virker.
//
// Krever bare bibliotekene som følger med ESP32-kjernen i Arduino IDE
// (WiFi.h og HTTPClient.h).

#include <WiFi.h>
#include <HTTPClient.h>

const char* WIFI_SSID = "navn-paa-nettet";
const char* WIFI_PASS = "passord";

// IP-adressen til maskinen som kjører Minecraft-serveren, port 8081, og /trigger/<navnet på triggeren>.
const char* RELAY_URL = "http://192.168.1.50:8081/trigger/esp32-kode";

// Samme nøkkel som i apiKeys i relay-konfigurasjonen. La stå tom hvis requireAuth = false.
const char* API_KEY = "bytt-til-en-lang-tilfeldig-nokkel";

void connectWifi() {
  if (WiFi.status() == WL_CONNECTED) return;
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Kobler til WiFi");
  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Tilkoblet, IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Fikk ikke kontakt med WiFi");
  }
}

// Sender tre sifre, for eksempel "352", som 1352.
// Returnerer true når relay har tatt imot koden (HTTP 202).
// 202 betyr "mottatt", ikke "riktig kode". Minecraft avgjør om døra åpnes.
bool sendCode(const String& digits) {
  if (digits.length() != 3) return false;
  for (unsigned int i = 0; i < digits.length(); i++) {
    if (!isDigit(digits[i])) return false;
  }
  String code = "1" + digits;

  connectWifi();
  if (WiFi.status() != WL_CONNECTED) return false;

  HTTPClient http;
  http.setTimeout(3000);
  http.begin(RELAY_URL);
  http.addHeader("Content-Type", "application/json");
  if (strlen(API_KEY) > 0) {
    http.addHeader("X-Api-Key", API_KEY);
  }

  // Viktig: koden i anførselstegn. Et tall uten anførselstegn blir 1352.0 og avvises av Minecraft.
  String body = "{\"data\":{\"code\":\"" + code + "\"}}";
  int status = http.POST(body);
  String svar = http.getString();
  http.end();

  Serial.printf("Sendte %s, svar %d: %s\n", body.c_str(), status, svar.c_str());
  return status == 202;
}

void setup() {
  Serial.begin(115200);
  connectWifi();
}

void loop() {
  // Her kobler du inn din egen kode for knapp og display.
  // Når de tre sifrene er tastet og bekreftet:
  //   bool ok = sendCode(sifre);   // for eksempel sendCode("352")
  //   vis "Sendt" eller "Ingen kontakt" på displayet
  //
  // Testmodus: skriv tre sifre i Serial Monitor og trykk Enter.
  if (Serial.available()) {
    String kode = Serial.readStringUntil('\n');
    kode.trim();
    if (kode.length() > 0) sendCode(kode);
  }
}
