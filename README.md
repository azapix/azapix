### SDK compatibility

Both SDKs target the inference listener. JSON methods return the decoded response. Streaming methods yield one decoded SSE data event at a tim

| HTTP operation | Node | Python |
| --- | --- | --- |
| GET /health | `health()` | `health()` |
| GET /v1/models | `models()` | `models()` |
| POST /v1/chat/completions | `chat(body)`, `streamChat(body)` | `chat(body)`, `stream_chat(body)` |
| POST /v1/embeddings | `embeddings(body)` | `embeddings(body)` |
| POST /tokenize | `tokenize(body)` | `tokenize(body)` |

Node accepts a request deadline in milliseconds and an optional abort signal for streaming. Python accepts a socket timeout in seconds. Closin

See the [contributor guide](CONTRIBUTING.md) for regression tests and benchmark reporting.

