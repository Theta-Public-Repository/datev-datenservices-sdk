# Technischer HTTP-Log (Deutsch)

Jeder Gateway-Aufruf kann geloggt werden (≥ 14 Tage Aufbewahrung empfohlen):

**Request:** Zeitstempel (≥ hh:mm:ss), Verb + URL inkl. Query, Header **ohne** `Authorization`, Body (große Payloads nur referenzieren).

**Response:** Zeitstempel, Status + Message, Header inkl. `X-Global-Transaction-ID` / `V-Cap-Request-ID`, Body nur bei Fehlern und Status-Abfragen (keine personenbezogenen GET-Payloads speichern).

**Niemals loggen:** Access-Token, Refresh-Token, Client-Secret.

English: [http-logging.en.md](http-logging.en.md)
