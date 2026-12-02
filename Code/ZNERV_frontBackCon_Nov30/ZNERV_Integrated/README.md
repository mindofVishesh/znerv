# ZNERV — local simulation prototype

React / FastAPI / SQLite / Python device gateway with mock, USB and BLE simulation transports. Electrical output is disabled in the integration firmware. Do not connect stimulation hardware to people. The original electrical firmware is retained for reference and is not supported by the simulation gateway.

## Setup (deferred until integration testing)

Use Node 22.13+ (or a compatible newer LTS release) and Python 3.11+. From the project root, run `npm ci`. In `backend`, create `.venv` with `python3 -m venv .venv`, activate it and install `pip install -r requirements.txt`. Follow [configuration and authenticator enrollment](docs/FINAL_SOFTWARE.md). Start the backend and frontend using `bash scripts/start-backend.sh` and `bash scripts/start-frontend.sh` in separate terminals. Open http://127.0.0.1:5173. Default transport is mock. Use synthetic data only; do not expose the application to the network.

## Review and validation

See [source review](docs/INTEGRATION_REVIEW.md), [BLE](docs/BLE.md), [persistence](docs/PERSISTENCE.md), and [diagnostics](docs/DIAGNOSTICS.md). Earlier documentation describes historical frontend-only implementations, not the current architecture. Tests and builds remain deferred at the user's request. No electrical, security, accessibility or clinical validation is claimed.
