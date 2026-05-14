# FMCG Intel Web Frontend

This folder contains the web frontend that connects to the FMCG Intel backend API.

## Structure

- `index.html` - Main Command Center Dashboard
- `ai-copilot.html` - AI Copilot Interface
- `trend-radar.html` - Trend Analysis Dashboard
- `competitor-lens.html` - Competitor Analysis
- `consumer-segments.html` - Consumer Segmentation View
- `festival-intel.html` - Festival Intelligence Dashboard
- `api-client.js` - API client library for backend communication

## Backend Connection

The frontend connects to the backend API at `http://localhost:8080`.

### Available API Endpoints

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/api/health` | GET | Health check status |
| `/api/forecast` | GET | Get demand forecasts |
| `/api/anomalies` | GET | Get anomaly detection results |
| `/api/config` | GET | Get server configuration |
| `/api/config/reload` | POST | Reload configuration |

### API Client Features

- Auto-connects to backend on page load
- Shows connection status indicator in header
- Auto-refreshes data every 30 seconds
- Manual refresh button available
- Updates dashboard with live forecast and anomaly data

## Usage

### Option 1: Backend Serves Frontend (Recommended)

1. Build and run the backend server:
   ```bash
   cd fmcg_intel/build
   cmake ..
   make
   ./fmcg_intel_api --config ../data/config.json --mode server
   ```

2. Open browser to `http://localhost:8080/`

The backend automatically serves the static files from the `web` directory.

### Option 2: Separate Web Server

You can also serve the frontend using any static file server:

```bash
cd fmcg_intel/web
python -m http.server 3000
```

Then open `http://localhost:3000/`. The API client will still connect to `localhost:8080`.

## Configuration

Edit `api-client.js` to change the API base URL:

```javascript
const API_BASE_URL = 'http://localhost:8080'; // Change this if backend runs elsewhere
```

## Troubleshooting

- **Connection Failed**: Ensure backend is running on port 8080
- **CORS Errors**: Backend has CORS enabled for all origins (`*`)
- **404 Errors**: Check that `web_dir` in config.json points to correct directory
