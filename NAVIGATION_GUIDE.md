# Forge FMCG Intelligence - Navigation Guide

## Application Structure

### Main Navigation

| Page | URL | Description | Active Nav |
|------|-----|-------------|------------|
| **Dashboard** | `/index.html` | Command Center - Main overview with KPIs | Dashboard |
| **Intelligence** | `/ai-copilot.html` | AI Copilot Interface | Intelligence |
| **Consumers** | `/consumer-segments.html` | Consumer Segmentation Analysis | Consumers |
| **Innovation** | `/festival-intel.html` | Festival Intelligence & Innovation | Innovation |
| **Analytics** | `/trend-radar.html` | Trend Analysis & Forecasting | Analytics |
| **Competitor Lens** | `/competitor-lens.html` | Competitor Analysis (under Tools) | - |

### Navigation Features

- **Active State**: Current page highlighted with orange left border and background
- **Hover Effects**: All nav items highlight on hover
- **Tools Section**: Special section for Competitor Lens
- **Forge Logo**: Clickable link to Dashboard

## API Endpoints Connected

| Endpoint | Method | Used By | Description |
|----------|--------|---------|-------------|
| `/api/health` | GET | All pages | Connection status check |
| `/api/forecast` | GET | Dashboard, Analytics | Demand forecasting data |
| `/api/anomalies` | GET | Dashboard, Trend Radar | Anomaly detection results |
| `/api/config` | GET | Settings (optional) | Server configuration |
| `/api/config/reload` | POST | Settings (optional) | Reload configuration |

## API Client Features

- **Auto-connect**: Connects to backend on page load
- **Status Indicator**: Shows "Connected" (green) or "Disconnected" (red) in header
- **Auto-refresh**: Polls for new data every 30 seconds
- **Manual Refresh**: Button to manually refresh data
- **Live Updates**: Updates dashboard cards with real API data

## Page-Specific Connections

### Dashboard (index.html)
- Displays API connection status
- Shows forecast count in "Emerging This Week"
- Shows anomaly alerts in "Trend Radar" section
- Auto-updates every 30 seconds

### Trend Radar (trend-radar.html)
- Connected to `/api/anomalies` for trend detection
- Displays forecast data from `/api/forecast`

### Consumer Segments (consumer-segments.html)
- Uses static segmentation data
- Ready for consumer API integration

### Festival Intel (festival-intel.html)
- Displays festival calendar data
- Ready for seasonal forecasting API

### AI Copilot (ai-copilot.html)
- Interactive AI interface
- Ready for chat/assistant API

### Competitor Lens (competitor-lens.html)
- Competitor analysis dashboard
- Ready for competitive intelligence API

## Running the Application

### Option 1: Mock Server (Current)
```bash
python mock_server.py
```
- Frontend: http://localhost:8080/
- API endpoints available at same port

### Option 2: C++ Backend (Production)
```bash
cd fmcg_intel/build
cmake ..
make
./fmcg_server --config ../data/config.json --mode server
```

## File Locations

```
fmcg_intel/web/
├── index.html           (Dashboard - Command Center)
├── ai-copilot.html      (AI Copilot)
├── trend-radar.html     (Trend Analytics)
├── competitor-lens.html (Competitor Analysis)
├── consumer-segments.html (Consumer Segments)
├── festival-intel.html  (Festival Intelligence)
├── api-client.js        (API client library)
└── README.md            (Setup instructions)
```

## Quick Start

1. **Start the server**:
   ```bash
   python mock_server.py
   ```

2. **Open Dashboard**:
   http://localhost:8080/

3. **Navigate** using the left sidebar to explore all modules

4. **Check API Status** in the header (should show "Connected")

5. **All pages connected** with proper navigation links
