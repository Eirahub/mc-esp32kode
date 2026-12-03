# Dette må du endre på ESP32-kortet

Denne fila handler bare om kortet. Oppsett av serveren står i [README.md](README.md).

## Før og etter

**I dag** kommer koden inn i Minecraft som kommandoen `/trigger esp32code set 1352`. Datapakken sjekker koden for spillere som står innen 8 blokker fra døra, og åpner døra når koden er riktig.

**Med relay** sender kortet koden over WiFi til Minecraft-serveren. Relay er en mod (eller plugin) på serveren som tar imot meldingen og setter den samme verdien for spilleren som `/trigger` gjorde. Datapakken merker ingen forskjell, og den trenger ingen endring for å ta imot koden.

```
Før:   spiller ved døra  ->  /trigger esp32code set 1352  ->  datapakken  ->  døra
Etter: ESP32-kortet  ->  WiFi  ->  relay på serveren  ->  datapakken  ->  døra
```

Kortet trenger ikke vite noe om Minecraft. Det sender én HTTP-forespørsel når koden er tastet.

## Ett spørsmål du må svare på først

Datapakken sjekker koden `1352`. Skiltet ved døra sier "Tre. Fem. To.", og kortet ditt tar en kode på 3 sifre. Vi har tolket det slik:

- Spilleren taster `352` på kortet.
- Kortet sender `1` foran sifrene, altså `1352`.

Med `1` foran virker også koder som starter med null: `052` blir `1052`. Uten den ville Minecraft lest `052` som `52`.

Er dette riktig? Hvis ikke, har du to valg:

- Endre `1352` til `352` i `data/esp32_lock/function/attempt.mcfunction` og send sifrene uten `1` foran. Da kan koden ikke starte med null.
- Fortell oss hvordan du har tenkt, så tilpasser vi oppsettet.

## Forespørselen kortet skal sende

| | |
|---|---|
| Metode | `POST` |
| Adresse | `http://<server-ip>:8081/trigger/esp32-kode` |
| Header | `Content-Type: application/json` |
| Header | `X-Api-Key: <nøkkelen>` (når API-nøkkel er slått på, se README) |
| Body | `{"data":{"code":"1352"}}` |

To ting er lette å gjøre feil:

- Koden skal ligge inne i `data`. `{"code":"1352"}` alene blir ikke brukt.
- Koden skal stå i anførselstegn, som tekst. `{"code":1352}` blir til `1352.0`, og Minecraft avviser det.

Begge feilene gir likevel svaret `202`, så du ser dem bare i serverloggen.

## Hvor i koden din det skal inn

Kopier `connectWifi()` og `sendCode()` fra [esp32-eksempel/kodelas_relay/kodelas_relay.ino](esp32-eksempel/kodelas_relay/kodelas_relay.ino) inn i koden din, og fyll inn de fire verdiene øverst:

```cpp
const char* WIFI_SSID = "navn-paa-nettet";
const char* WIFI_PASS = "passord";
const char* RELAY_URL = "http://192.168.1.50:8081/trigger/esp32-kode";
const char* API_KEY   = "samme-nokkel-som-paa-serveren";
```

Kall `connectWifi()` i `setup()`.

Der koden din i dag gjør noe med koden når spilleren har tastet det tredje sifferet og bekreftet med knappen, kaller du `sendCode()` med de tre sifrene som tekst:

```cpp
bool ok = sendCode("352");   // sender {"data":{"code":"1352"}}
```

`sendCode()` sjekker at det er tre sifre, legger til `1` foran, kobler til WiFi igjen hvis forbindelsen har falt ut, og venter høyst 3 sekunder på svar.

Skal kortet ikke lenger sende koden på den gamle måten, fjerner du den delen.

## Hva displayet bør vise

`sendCode()` returnerer `true` når serveren svarer `202`. Det betyr at koden er mottatt, ikke at den er riktig. Om døra åpnes, ser spilleren i Minecraft.

| Situasjon | Forslag til tekst |
|-----------|-------------------|
| `true` (svar 202) | Sendt |
| Ingen WiFi, eller ingen svar fra serveren | Ingen kontakt |
| Svar 401 (feil API-nøkkel) | Feil nøkkel |
| Svar 404 (triggeren finnes ikke) | Ikke satt opp |

Vil du skille mellom svarene, kan du la `sendCode()` returnere statuskoden fra `http.POST()` i stedet for `true` eller `false`. `-1` og andre negative tall betyr at kortet ikke fikk kontakt.

## Sjekkliste

- [ ] Svart på spørsmålet om `352` og `1` foran.
- [ ] Relay er installert og satt opp på serveren (README, steg 1 til 4).
- [ ] Testet fra PC-en med `test/send-kode.ps1` eller `test/send-kode.sh`, og døra åpnes (README, steg 5).
- [ ] Fylt inn `WIFI_SSID`, `WIFI_PASS`, `RELAY_URL` og `API_KEY` i koden din.
- [ ] `connectWifi()` kalles i `setup()`.
- [ ] `sendCode()` kalles med tre sifre når koden er bekreftet.
- [ ] Displayet viser svaret.
- [ ] Testet med Serial Monitor (115200 baud): skriv `352`, se `svar 202` i loggen.
- [ ] Stått innen 8 blokker fra døra i spillet, tastet koden på kortet, og døra åpnes.

Får du ikke kontakt, eller døra ikke åpnes, se Feilsøking i [README.md](README.md#feilsøking).
