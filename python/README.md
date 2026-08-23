# Python SDK (`datev_sdk`)

```bash
cd python
python -m venv .venv
# Windows: .venv\Scripts\activate
pip install -e ".[dev]"
pytest
```

## Minimal connect sample

See `examples/connect_sample.py`. Set env vars from root `.env.example`.

```python
from datev_sdk.models import OAuthClientConfig, Environment
from datev_sdk.oauth import OAuthPkceClient, InMemoryTokenStore

config = OAuthClientConfig(
    client_id="...",
    client_secret="...",
    redirect_uri="http://localhost:8765/callback",
    environment=Environment.SANDBOX,
)
oauth = OAuthPkceClient(config, InMemoryTokenStore())
url, session = await oauth.start_authorize("buchungsdatenservice")
# open url in browser, then:
# record = await oauth.complete_callback(code, state)
```
