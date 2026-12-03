# Sender en kode til relay akkurat slik ESP32 gjør. Bruk den for å teste uten ESP32.
#
# Eksempel:
#   pwsh -File send-kode.ps1 -Kode 1352
#   pwsh -File send-kode.ps1 -Kode 1352 -Url http://192.168.1.50:8081/trigger/esp32-kode -ApiKey min-nokkel
param(
    [Parameter(Mandatory = $true)][string]$Kode,
    [string]$Url = "http://127.0.0.1:8081/trigger/esp32-kode",
    [string]$ApiKey = ""
)

$headers = @{}
if ($ApiKey) { $headers["X-Api-Key"] = $ApiKey }

$body = @{ data = @{ code = $Kode } } | ConvertTo-Json -Compress
try {
    $svar = Invoke-WebRequest -Method Post -Uri $Url -Body $body -ContentType "application/json" -Headers $headers -UseBasicParsing
    "Status $($svar.StatusCode): $($svar.Content)"
} catch {
    "Feil: $($_.Exception.Message)"
}
