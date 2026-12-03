# ESP32-kodelås koblet til Minecraft med Narratimo Relay

Dette repoet kobler ESP32-kodelåsen din til Minecraft. Du taster en kode på ESP32-en, ESP32-en sender koden over WiFi til Minecraft-serveren, og datapakken din sjekker koden og åpner jerndøra.

Datapakken fungerer som før. Det eneste nye er at koden kommer fra ESP32-en over nettverket i stedet for fra `/trigger` i chatten.

Det du må endre på ESP32-kortet, står samlet i [ESP32-ENDRINGER.md](ESP32-ENDRINGER.md). Denne fila handler mest om serveren.

## Før og etter

| | I dag | Med relay |
|---|---|---|
| Hvordan koden kommer inn | Kommandoen `/trigger esp32code set 1352` i spillet | Kortet sender koden over WiFi til serveren |
| Hvem som sender | Spilleren ved døra | ESP32-kortet |
| Hva som må installeres | Datapakken | Datapakken og relay på serveren |
| Endring i datapakken | | Ingen for å ta imot koden (men se [En feil i datapakken du bør rette](#en-feil-i-datapakken-du-bør-rette)) |
| Endring på kortet | | Én HTTP-forespørsel når koden er tastet, se [ESP32-ENDRINGER.md](ESP32-ENDRINGER.md) |

Relay setter den samme verdien som `/trigger` gjorde, så datapakken sjekker koden og åpner døra akkurat som før.

## Innhold

- [Før og etter](#før-og-etter)
- [Slik henger det sammen](#slik-henger-det-sammen)
- [Hva som ligger i repoet](#hva-som-ligger-i-repoet)
- [Hva datapakken gjør](#hva-datapakken-gjør)
- [ESP32-kortet og den 3-sifrede koden](#esp32-kortet-og-den-3-sifrede-koden)
- [En feil i datapakken du bør rette](#en-feil-i-datapakken-du-bør-rette)
- [Krav](#krav)
- [Steg 1: Installer relay på serveren](#steg-1-installer-relay-på-serveren)
- [Steg 2: Installer datapakken og bygg låsen](#steg-2-installer-datapakken-og-bygg-låsen)
- [Steg 3: Sett opp relay](#steg-3-sett-opp-relay)
- [Steg 4: Åpne for nettverket](#steg-4-åpne-for-nettverket)
- [Steg 5: Test uten ESP32](#steg-5-test-uten-esp32)
- [Steg 6: Koble til ESP32](#steg-6-koble-til-esp32)
- [Hva ESP32 må sende](#hva-esp32-må-sende)
- [Alternativ: MQTT i stedet for HTTP](#alternativ-mqtt-i-stedet-for-http)
- [Feilsøking](#feilsøking)
- [Begrensninger du bør kjenne til](#begrensninger-du-bør-kjenne-til)
- [Sikkerhet](#sikkerhet)
- [Hva som er testet](#hva-som-er-testet)

## Slik henger det sammen

```
 ESP32-kort med display og knapp
   |  spilleren taster 3 5 2, kortet sender 1352
   |
   |  HTTP POST  http://<server-ip>:8081/trigger/esp32-kode
   |  body: {"data":{"code":"1352"}}
   v
 Narratimo Relay (mod eller plugin på Minecraft-serveren)
   |
   |  kjører kommandoen
   |  scoreboard players set @a esp32code 1352
   v
 Datapakken esp32_lock (din egen)
   |
   |  spillere innen 8 blokker fra døra får koden sjekket
   |  riktig kode: redstone-blokk under døra i 8 sekunder
   v
 Jerndøra åpner seg
```

Relay er en liten HTTP-server som kjører inne i Minecraft-serveren. Når en forespørsel kommer inn, kjører relay en Minecraft-kommando. Her setter kommandoen poengsummen `esp32code` for spillerne, og datapakken din gjør resten slik den alltid har gjort.

## Hva som ligger i repoet

| Mappe | Innhold |
|-------|---------|
| `README.md` | Denne fila: relay, oppsett av serveren, test og feilsøking |
| `ESP32-ENDRINGER.md` | Det du må endre på ESP32-kortet, med sjekkliste |
| `datapakke/` | Datapakken din, uendret |
| `esp32-eksempel/kodelas_relay/` | Arduino-skisse som viser hvordan ESP32 sender koden |
| `test/` | Skript som sender en kode fra PC-en, slik at du kan teste uten ESP32 |

Relay ligger ikke i repoet, men som filer på [siste release](https://github.com/Eirahub/mc-esp32kode/releases/latest):

| Fil | Til |
|-----|-----|
| `narratimo-relay-server-fabric-MC1.21.11-v3.0.0.jar` | Fabric 1.21.11 |
| `narratimo-relay-server-neoforge-MC1.21.11-v3.0.0.jar` | NeoForge 1.21.11 |
| `narratimo-relay-paper-MC1.21-v3.0.0.jar` | Paper 1.21.x |

Du trenger bare én av de tre. Velg den som passer serveren din.

## Hva datapakken gjør

Dette er en gjennomgang av datapakken `esp32_lock`, slik at du ser hvor relay kobler seg på.

| Fil | Hva den gjør |
|-----|--------------|
| `load.mcfunction` | Lager poengsummene `esp32code` (type `trigger`) og `esp32timer` (type `dummy`). Kjøres ved oppstart og `/reload`. |
| `install.mcfunction` | Bygger rommet. Står du på steinmurstein med 5 x 4 x 5 blokker luft mot sør, bygger den et hult rom av steinmurstein, en jerndør mot nord, et skilt utenfor døra og en kiste med 3 smaragder inne i rommet. Den setter også et usynlig markør-entity (`esp32_lock_anchor`) i døråpningen. Det kan bare være én lås innen 20 blokker. |
| `tick.mcfunction` | Kjøres hver tick. Kjører `station` for hver lås, og nullstiller koden for spillere som står lenger enn 8 blokker fra en lås. |
| `station.mcfunction` | Teller ned dør-timeren, lukker døra når den når 0, sjekker koden til spillere innen 8 blokker, og gir alle i nærheten lov til å bruke `/trigger esp32code`. |
| `attempt.mcfunction` | Koden er riktig hvis den er `1352`. Ellers er den feil. |
| `correct.mcfunction` | Sjekker at døra og blokka under er intakte, setter en redstone-blokk under døra, setter timeren til 160 tick (8 sekunder) og viser "Rett kode! Døra er open." |
| `wrong.mcfunction` | Viser "Feil kode. Prøv igjen." |
| `unavailable.mcfunction` | Viser "Døra er ute av drift. Spør ein moderator." hvis døra eller blokka under ikke er der den skal. |
| `close.mcfunction` | Bytter redstone-blokka tilbake til steinmurstein, og døra lukker seg. |

Nyttig å vite:

- Koden er `1352`, og den står i `attempt.mcfunction`. Vil du ha en annen kode, endrer du tallet der.
- En kode større enn 0 blir sjekket. En negativ kode (for eksempel `-1`) gir alltid "Feil kode". ESP32-en kan bruke det hvis du vil melde feil uten å sende et ekte forsøk.
- Bare spillere innen 8 blokker fra døra får koden sjekket. Andre spillere merker ingenting.
- Døra står åpen i 8 sekunder (160 tick). Det står i `correct.mcfunction`.

Relay kobler seg på ett sted: den setter `esp32code` for spillerne. Det er det samme som `/trigger esp32code set 1352` gjør, bare at kommandoen kommer fra serveren i stedet for fra spilleren.

## ESP32-kortet og den 3-sifrede koden

ESP32-kortet er et eget kort på WiFi, med et display og en knapp. Spilleren bruker knappen til å taste inn en kode på 3 sifre, ser sifrene på displayet, og når koden er ferdig, sender kortet den til Minecraft gjennom relay.

Datapakken sjekker likevel koden `1352`, som har 4 sifre, mens skiltet ved døra sier "Tre. Fem. To." Vi tolker det slik:

- Koden spilleren taster på kortet er `352`.
- Kortet sender `1` foran sifrene, altså `1352`.

Den ekstra `1`-en gjør at koder som starter med null, også virker. `052` blir `1052`. Uten `1` foran ville Minecraft lest `052` som tallet `52`, og da kunne ikke `052` og `52` skilles fra hverandre. Eksempelskissen i `esp32-eksempel/` legger til `1` for deg i `sendCode()`.

Var ikke dette tanken, finnes det en enklere vei: endre `1352` til `352` i `attempt.mcfunction`, og send sifrene som de er. Da kan koden ikke starte med null.

Kortet trenger ikke vite noe om Minecraft. Det sender bare en HTTP-forespørsel. Alt som har med døra å gjøre, skjer i datapakken.

## En feil i datapakken du bør rette

Under testingen fant vi en feil i `install.mcfunction`. Den siste linja før `tellraw` er:

```mcfunction
summon minecraft:marker ~0.5 ~ ~0.5 {Tags:["esp32_lock_anchor"]}
```

Når du kjører `/function esp32_lock:install` fra chatten, er posisjonen din der du står, for eksempel midt i blokka (x = 0.5). Da havner markøren på `1.0`, altså i neste blokk, mens døra står i blokka du sto i. Hver gang noen taster riktig kode, leter `correct` etter døra der markøren er, finner den ikke, og viser "Døra er ute av drift". Det skjer når du står i den sørlige eller østlige halvdelen av blokka, altså omtrent tre av fire ganger.

Du har to måter å løse det på.

Bygg låsen med `align`, så den alltid regner fra hjørnet av blokka:

```
/execute align xyz run function esp32_lock:install
```

Eller rett datapakken, så den fungerer uansett hvordan den kjøres. Bytt linja over med:

```mcfunction
execute align xyz run summon minecraft:marker ~0.5 ~ ~0.5 {Tags:["esp32_lock_anchor"]}
```

Har du allerede bygget en lås som viser "ute av drift" ved riktig kode, fjerner du den gamle markøren og bygger på nytt:

```
/kill @e[type=minecraft:marker,tag=esp32_lock_anchor,distance=..5]
```

Datapakken i `datapakke/` er uendret, så du bestemmer selv.

## Krav

- Minecraft Java 1.21.11-server. Datapakken er laget for 1.21.11 (pack format 94.1).
- Én av disse:
  - Fabric: Fabric Loader 0.18.4 eller nyere, [Fabric API](https://modrinth.com/mod/fabric-api) for 1.21.11 og [Forge Config API Port](https://modrinth.com/mod/forge-config-api-port) 21.11.x for Fabric.
  - NeoForge for 1.21.11.
  - Paper 1.21.11 (eller en fork av Paper).
- Java 21.
- ESP32 og Minecraft-serveren på samme nettverk, eller en annen vei fra ESP32-en til serveren på port 8081.

Relay er en serverside-mod og krever en dedikert server. Spillerne trenger ikke installere noe. I enspiller fra en vanlig klient lastes den ikke.

## Steg 1: Installer relay på serveren

### Fabric

1. Last ned Fabric-fila fra [siste release](https://github.com/Eirahub/mc-esp32kode/releases/latest) og legg den i serverens `mods/`-mappe.
2. Legg også Fabric API og Forge Config API Port (begge for 1.21.11) i `mods/`. Uten Forge Config API Port starter ikke relay.
3. Start serveren.

### NeoForge

1. Last ned NeoForge-fila fra [siste release](https://github.com/Eirahub/mc-esp32kode/releases/latest) og legg den i serverens `mods/`-mappe.
2. Start serveren.

### Paper

1. Last ned Paper-fila fra [siste release](https://github.com/Eirahub/mc-esp32kode/releases/latest) og legg den i serverens `plugins/`-mappe.
2. Start serveren.

### Sjekk at relay kjører

Skriv i serverkonsollen (eller i chatten som operatør, med `/` foran):

```
relay status
```

Du skal se `HTTP: running`. I serverloggen står det `Relay HTTP Server started on 127.0.0.1:8081`.

## Steg 2: Installer datapakken og bygg låsen

1. Legg `datapakke/ESP32-kodelas-datapakke-1.21.11.zip` i `world/datapacks/` på serveren. Mappa heter det samme som verdenen din, ofte `world`.
2. Skriv `/reload` (eller start serveren på nytt).
3. Sjekk med `/datapack list` at pakken står som aktivert.
4. Gå dit du vil ha låsen. Stå på en blokk steinmurstein, med 5 x 4 x 5 blokker tom luft rett sør for deg. Skriv:

   ```
   /execute align xyz run function esp32_lock:install
   ```

   Se [En feil i datapakken du bør rette](#en-feil-i-datapakken-du-bør-rette) for hvorfor `align xyz` er med.

   Svarer spillet at funksjonen feilet, er det ikke nok luft rundt deg, du står ikke på steinmurstein, eller det finnes allerede en lås innen 20 blokker.

## Steg 3: Sett opp relay

Skriv to kommandoer i serverkonsollen. Fra chatten skriver du `/` foran.

Kommandoene er like på Fabric, NeoForge og Paper:

```
relay trigger create esp32-kode ESP32-kodelås
relay action add esp32-kode command scoreboard players set @a esp32code {code}
```

Relay-filene på releasen er bygget med en retting som gjør at `{code}` virker på alle tre. Bruker du en eldre relay 3.0.0 fra en utgivelse, må du skrive `${code}` på Fabric og `{{code}}` på Paper.

### Hva kommandoene gjør

1. `relay trigger create` lager en trigger som heter `esp32-kode`. Relay svarer med en gang på adressen `/trigger/esp32-kode`. Du trenger ikke starte serveren på nytt.
2. `relay action add ... command` sier at triggeren skal kjøre en kommando. Variabelen byttes ut med feltet `code` fra det ESP32-en sender.

Sjekk oppsettet:

```
relay trigger info esp32-kode
```

Du skal se `[0] command: scoreboard players set @a esp32code {code}`.

Oppsettet lagres som JSON-filer og overlever omstart:

- Fabric og NeoForge: `config/narratimo-relay-server/triggers/`
- Paper: `plugins/NarratimoRelayPaper/triggers/`

Skrev du feil variabel, fjerner du handlingen med `relay action remove esp32-kode 0` og legger den til på nytt.

## Steg 4: Åpne for nettverket

Relay lytter bare på `127.0.0.1` når den er nyinstallert. Da kommer bare maskinen som kjører serveren til. ESP32-en er en annen maskin, så dette må endres.

### Fabric og NeoForge

Rediger `config/narratimorelayserver-common.toml`:

```toml
[relayserver.http]
    port = 8081
    bindAddress = "0.0.0.0"

[relayserver.authentication]
    requireAuth = true
    apiKeys = ["bytt-til-en-lang-tilfeldig-nokkel"]
```

### Paper

Rediger `plugins/NarratimoRelayPaper/config.yml`:

```yaml
http:
  port: 8081
  bind-address: "0.0.0.0"
  authentication:
    require-auth: true
    api-keys:
      - "bytt-til-en-lang-tilfeldig-nokkel"
```

Start serveren på nytt etter endringen. I loggen skal det nå stå `Relay HTTP Server started on 0.0.0.0:8081`.

### Brannmur

På Windows må port 8081 slippes inn. Kjør i PowerShell som administrator:

```powershell
New-NetFirewallRule -DisplayName "Narratimo Relay 8081" -Direction Inbound -Protocol TCP -LocalPort 8081 -Action Allow -Profile Private
```

På Linux med ufw: `sudo ufw allow 8081/tcp`.

### Finn IP-adressen til serveren

- Windows: `ipconfig`, se etter IPv4-adressen, for eksempel `192.168.1.50`.
- Linux og macOS: `ip addr` eller `ifconfig`.

Denne adressen skal inn i ESP32-koden.

### Server hos en vertstjeneste

Kjører serveren hos en leverandør (for eksempel Shockbyte eller Apex), må du få en ekstra port åpnet hos dem og bruke den i stedet for 8081. Da går trafikken over internett, så bruk API-nøkkel, og gjør den lang og tilfeldig.

## Steg 5: Test uten ESP32

Stå innen 8 blokker fra døra i spillet. Send koden fra PC-en med ett av skriptene i `test/`. Skriptene sender tallet slik kortet gjør etter at `1` er lagt til, så du skriver `1352`, ikke `352`.

PowerShell på Windows:

```powershell
pwsh -File test/send-kode.ps1 -Kode 1352 -Url http://192.168.1.50:8081/trigger/esp32-kode -ApiKey bytt-til-en-lang-tilfeldig-nokkel
```

curl på macOS, Linux eller Git Bash:

```sh
URL=http://192.168.1.50:8081/trigger/esp32-kode API_KEY=bytt-til-en-lang-tilfeldig-nokkel sh test/send-kode.sh 1352
```

Svaret skal være:

```json
{"success":true,"status":"queued","triggerId":"esp32-kode","actionCount":1}
```

I serverloggen står det `Set [esp32code] for <spillernavn> to 1352`. I spillet ser du "Rett kode! Døra er open." og døra åpner seg i 8 sekunder. Send `1111` og du får "Feil kode. Prøv igjen."

Du kan også teste datapakken alene, uten relay, ved å skrive i chatten:

```
/trigger esp32code set 1352
```

Virker det, men ikke via relay, ligger feilen mellom ESP32 og relay. Se [Feilsøking](#feilsøking).

## Steg 6: Koble til ESP32

Åpne `esp32-eksempel/kodelas_relay/kodelas_relay.ino` i Arduino IDE. Skissen bruker bare `WiFi.h` og `HTTPClient.h`, som følger med ESP32-kjernen.

1. Fyll inn `WIFI_SSID`, `WIFI_PASS`, `RELAY_URL` og `API_KEY`.
2. Kopier funksjonene `connectWifi()` og `sendCode()` inn i din egen kode.
3. Når spilleren har tastet tre sifre og bekrefter, kaller du `sendCode("352")` med sifrene. Funksjonen legger til `1` foran og sender `1352`.
4. Bruk returverdien til å vise noe på displayet. `true` betyr at relay tok imot koden, ikke at den var riktig, så "Sendt" passer bedre enn "Riktig". `false` betyr at kortet ikke fikk kontakt, for eksempel "Ingen kontakt".

Skissen har en testmodus: last den opp, åpne Serial Monitor på 115200 baud, skriv `352` og trykk Enter.

## Hva ESP32 må sende

Dette er hele kontrakten. Alt som sender dette, virker, også andre mikrokontrollere, en Raspberry Pi eller et Python-skript.

| | |
|---|---|
| Metode | `POST` |
| Adresse | `http://<server-ip>:8081/trigger/esp32-kode` |
| Header | `Content-Type: application/json` |
| Header (når API-nøkkel er på) | `X-Api-Key: <nøkkelen>` eller `Authorization: Bearer <nøkkelen>` |
| Body | `{"data":{"code":"1352"}}` |

Svar fra relay:

| Status | Betyr |
|--------|-------|
| `202` | Relay har tatt imot koden og kjører kommandoen. Sier ingenting om koden var riktig. |
| `401` | Feil eller manglende API-nøkkel. |
| `403` | Triggeren er slått av. Slå den på med `relay trigger enable esp32-kode`. |
| `404` | Triggeren finnes ikke. Sjekk navnet med `relay trigger list`. |
| `429` | For mange forespørsler fra samme IP (mer enn 100 i minuttet). |

### Koden ligger inne i `data`

Feltet `code` må ligge inne i `data`: `{"data":{"code":"1352"}}`. Sender du bare `{"code":"1352"}`, får du `202`, men variabelen blir ikke byttet ut, og Minecraft avviser kommandoen.

### Send koden som tekst

Skriv koden i anførselstegn: `"1352"`. Sender du `1352` uten anførselstegn, gjør relay tallet om til `1352.0`, og Minecraft avviser det med `Invalid integer '1352.0'`. Relay svarer fortsatt `202`, så feilen er lett å overse.

### Hva koden kan inneholde

Relay sjekker verdien før den settes inn i kommandoen. Den må være ett ord på høyst 64 tegn, med bare bokstavene A til Z, tall, `_`, `.`, `:`, `~` og `-`. Mellomrom, `@`, æ, ø og å gjør at kommandoen hoppes over. Det er en sikkerhetssperre, slik at ingen kan sende inn en kode som legger til egne kommandoer.

For datapakken må koden i tillegg være et heltall, fordi `esp32code` er en poengsum.

## Alternativ: MQTT i stedet for HTTP

Har du en MQTT-broker (for eksempel Mosquitto) og vil heller bruke den, kan relay abonnere på et emne. Da sender ESP32-en bare koden som ren tekst, for eksempel `1352`, på emnet. Variabelen heter da `mqttPayload`.

Fabric:

```
relay trigger create esp32-kode-mqtt ESP32-kodelås via MQTT
relay action add esp32-kode-mqtt command scoreboard players set @a esp32code ${mqttPayload}
relay mqtt subscribe esp32/kodelas/kode esp32-kode-mqtt 192.168.1.20 1883
```

På NeoForge skriver du `{mqttPayload}`, på Paper `{{mqttPayload}}`.

Bytt ut `192.168.1.20` med adressen til brokeren. HTTP er enklest å komme i gang med, så start der hvis du ikke allerede bruker MQTT. MQTT-oppsettet er ikke testet like grundig som HTTP.

## Feilsøking

Slå på logging av forespørsler for å se hva relay tar imot. Fabric og NeoForge, i `config/narratimorelayserver-common.toml`:

```toml
[relayserver.httpDebug]
    loggingEnabled = true
    logBodies = true
```

På Paper heter det `debug-logging` i `config.yml`. Start serveren på nytt og se i serverloggen.

| Det du ser | Årsak | Løsning |
|------------|-------|---------|
| ESP32 får ikke kontakt (timeout, `-1` fra `http.POST`) | Relay lytter bare på `127.0.0.1`, brannmuren stopper port 8081, eller feil IP | Se [Steg 4](#steg-4-åpne-for-nettverket). Test med skriptet i `test/` fra en annen PC på samme nett. |
| `BindException: Address already in use` i serverloggen | Et annet program bruker port 8081 | Velg en annen port i konfigurasjonen, for eksempel 8090, og bruk den i ESP32-koden. |
| Rare svar (for eksempel `200` eller en HTML-side) | Et annet program svarer på porten, ikke relay | Samme løsning som over. Relay svarer alltid med JSON. |
| `401 Unauthorized` | API-nøkkelen mangler eller er feil | Samme nøkkel i ESP32-koden og i relay-konfigurasjonen. |
| `404 Trigger 'esp32-kode' not found` | Triggeren finnes ikke, eller adressen er skrevet feil | `relay trigger list`. Adressen er `/trigger/esp32-kode`. |
| `202`, loggen sier `Expected integer` og viser `{code}` | `code` ligger ikke inne i `data`, eller du bruker en eldre relay som trenger en annen skrivemåte | Se [Hva ESP32 må sende](#hva-esp32-må-sende) og [Steg 3](#steg-3-sett-opp-relay). |
| `202`, loggen sier `Invalid integer '1352.0'` | Koden ble sendt som tall | Send `"1352"` med anførselstegn. |
| `202`, loggen sier `Command SKIPPED ... not a single plain token` | Koden har tegn relay ikke slipper gjennom | Send bare sifre. |
| `202`, loggen sier `Set [esp32code] for ...`, men ingenting skjer | Ingen spiller står innen 8 blokker fra døra | Gå nærmere døra. |
| `202`, loggen sier `No player was found` | Ingen spillere er logget inn | Logg inn og gå til døra. |
| `202`, loggen sier `Command DENIED by allowlist` | `scoreboard` er fjernet fra listen over tillatte kommandoer | Legg `scoreboard` tilbake i `allowlist` under `commandSecurity` (Paper: `command-security`), eller la listen være tom for standardlisten. |
| "Døra er ute av drift" ved riktig kode | Markøren står i feil blokk, eller døra eller blokka under er ødelagt | Se [En feil i datapakken du bør rette](#en-feil-i-datapakken-du-bør-rette). |

## Begrensninger du bør kjenne til

- Svaret `202` betyr bare at relay tok imot koden. ESP32-en får ikke vite om koden var riktig. Vil du vise grønt eller rødt lys på ESP32-en, må Minecraft sende et svar tilbake, for eksempel med en egen trigger som har en HTTP- eller MQTT-handling. Det er ikke satt opp her.
- Alle spillere innen 8 blokker fra døra får koden sjekket samtidig, og alle ser meldingen. Står ingen ved døra, skjer ingenting.
- Koden sendes som vanlig tekst over HTTP. På et lokalt nett hjemme eller i et klasserom er det greit. Over internett kan andre i prinsippet lese den.
- Endrer du navnet på poengsummen `esp32code` i datapakken, må kommandoen i relay endres også.

## Sikkerhet

- Relay kjører kommandoer på serveren med operatørrettigheter. Derfor slipper den bare gjennom en kort liste med trygge kommandoer, som `scoreboard`, `say` og `title`. Ikke slå av denne listen (`enforced = true`).
- Bruk API-nøkkel når relay lytter på `0.0.0.0`. Uten nøkkel kan alle på nettet sende koder, og prøve alle 9999 kodene. Begrensningen på 100 forespørsler i minuttet bremser det, men stopper det ikke.
- Lag nøkkelen tilfeldig, for eksempel med `pwsh -c "[guid]::NewGuid()"` eller `openssl rand -hex 16`.
- Ikke legg WiFi-passordet eller API-nøkkelen i et offentlig git-repo sammen med ESP32-koden.

## Hva som er testet

Oppsettet er kjørt ende til ende på en ekte Fabric 1.21.11-server med Fabric API 0.139.5, Forge Config API Port 21.11.1, denne datapakken og relay 3.0.0, med en testspiller ved døra:

| Test | Resultat |
|------|----------|
| `{"data":{"code":"1352"}}` til `/trigger/esp32-kode`, lås bygget med `align xyz` | `202`, redstone-blokk under døra, døra åpen |
| 9 sekunder etter | Døra lukket, steinmurstein tilbake |
| Kode `1111` | `202`, døra forblir lukket |
| Kode som tall (`1352`) | `202`, Minecraft avviser `1352.0`, døra lukket |
| Kode `1352 @e` | `202`, kommandoen hoppes over av sikkerhetssperren |
| Spilleren 20 blokker unna | `202`, ingenting skjer |
| Lås bygget uten `align`, spiller midt i blokka | Markøren havner i feil blokk, døra åpnes ikke |
| Ukjent trigger | `404` |
| `{code}`, `${code}` og `{{code}}` med de rettede relay-filene | Alle tre åpner døra |
| `0.0.0.0` og API-nøkkel, kalt fra LAN-adressen | Uten nøkkel og med feil nøkkel `401`, med `X-Api-Key` og `Authorization: Bearer` `202` |

De samme testene av relay er også kjørt på en NeoForge 1.21.11-server (NeoForge 21.11.38-beta) med en testspiller, med samme resultat. Paper-utgaven er bygget fra samme kode, men ikke kjørt på en server. ESP32-skissen er ikke kjørt på et kort; HTTP-forespørselen den sender, er testet med skriptene i `test/`.

## Mer dokumentasjon

Narratimo Relay kan mer enn dette: sende redstone-signal direkte, kringkaste meldinger, sende HTTP- og MQTT-meldinger ut fra Minecraft og mer. Spør Eira hvis du vil bruke mer av det.
