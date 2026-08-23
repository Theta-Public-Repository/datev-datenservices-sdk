# Technical HTTP log (English)

Log every gateway exchange (≥ 14 days retention recommended):

**Request:** timestamp (≥ hh:mm:ss), verb + full URL including query, headers **without** `Authorization`, body (large payloads may be referenced).

**Response:** timestamp, status + message, headers including `X-Global-Transaction-ID` / `V-Cap-Request-ID`, body only for errors and status polls (do not store personal GET payloads).

**Never log:** access tokens, refresh tokens, client secret.

German: [http-logging.md](http-logging.md)
