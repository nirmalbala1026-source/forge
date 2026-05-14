// API Client for FMCG Intel Backend
const API_BASE_URL = 'http://localhost:8080';

class FMCGIntelAPI {
    constructor(baseUrl = API_BASE_URL) {
        this.baseUrl = baseUrl;
        this.status = { connected: false, lastError: null };
    }

    async fetchHealth() {
        try {
            const response = await fetch(`${this.baseUrl}/api/health`);
            if (!response.ok) throw new Error(`HTTP ${response.status}`);
            const data = await response.json();
            this.status.connected = true;
            this.status.lastError = null;
            return data;
        } catch (error) {
            this.status.connected = false;
            this.status.lastError = error.message;
            console.error('Health check failed:', error);
            return { status: 'error', error: error.message };
        }
    }

    async fetchForecasts(days = 7) {
        try {
            const response = await fetch(`${this.baseUrl}/api/forecast?days=${days}`);
            if (!response.ok) throw new Error(`HTTP ${response.status}`);
            return await response.json();
        } catch (error) {
            console.error('Forecast fetch failed:', error);
            return { forecasts: [], error: error.message };
        }
    }

    async fetchAnomalies() {
        try {
            const response = await fetch(`${this.baseUrl}/api/anomalies`);
            if (!response.ok) throw new Error(`HTTP ${response.status}`);
            return await response.json();
        } catch (error) {
            console.error('Anomalies fetch failed:', error);
            return { anomalies: [], error: error.message };
        }
    }

    async fetchConfig() {
        try {
            const response = await fetch(`${this.baseUrl}/api/config`);
            if (!response.ok) throw new Error(`HTTP ${response.status}`);
            return await response.json();
        } catch (error) {
            console.error('Config fetch failed:', error);
            return {};
        }
    }

    async reloadConfig() {
        try {
            const response = await fetch(`${this.baseUrl}/api/config/reload`, { method: 'POST' });
            if (!response.ok) throw new Error(`HTTP ${response.status}`);
            return await response.json();
        } catch (error) {
            console.error('Config reload failed:', error);
            return { error: error.message };
        }
    }

    isConnected() {
        return this.status.connected;
    }
}

// Dashboard Integration
class DashboardIntegration {
    constructor() {
        this.api = new FMCGIntelAPI();
        this.refreshInterval = null;
    }

    init() {
        this.updateConnectionStatus();
        this.fetchAndDisplayData();
        
        // Auto-refresh every 30 seconds
        this.refreshInterval = setInterval(() => {
            this.fetchAndDisplayData();
        }, 30000);

        // Bind UI buttons
        this.bindButtons();
    }

    bindButtons() {
        // Add refresh button listener
        const refreshBtn = document.getElementById('refresh-data');
        if (refreshBtn) {
            refreshBtn.addEventListener('click', () => this.fetchAndDisplayData());
        }
    }

    async updateConnectionStatus() {
        const health = await this.api.fetchHealth();
        const statusEl = document.getElementById('api-status');
        const dotEl = document.getElementById('api-status-dot');
        
        if (statusEl) {
            if (health.status === 'ok') {
                statusEl.textContent = 'Connected';
                statusEl.classList.remove('text-error');
                statusEl.classList.add('text-secondary');
            } else {
                statusEl.textContent = 'Disconnected';
                statusEl.classList.remove('text-secondary');
                statusEl.classList.add('text-error');
            }
        }
        
        if (dotEl) {
            if (health.status === 'ok') {
                dotEl.classList.remove('bg-error');
                dotEl.classList.add('bg-secondary');
            } else {
                dotEl.classList.remove('bg-secondary');
                dotEl.classList.add('bg-error');
            }
        }
    }

    async fetchAndDisplayData() {
        await this.updateConnectionStatus();
        
        if (!this.api.isConnected()) {
            console.warn('API not connected, skipping data fetch');
            return;
        }

        // Fetch forecasts
        const forecasts = await this.api.fetchForecasts(7);
        this.updateForecastDisplay(forecasts);

        // Fetch anomalies
        const anomalies = await this.api.fetchAnomalies();
        this.updateAnomaliesDisplay(anomalies);
    }

    updateForecastDisplay(data) {
        const container = document.getElementById('forecast-data');
        if (!container || !data.forecasts) return;

        const forecastCount = data.forecasts.length;
        
        // Update forecast summary
        const summaryEl = document.getElementById('forecast-summary');
        if (summaryEl) {
            summaryEl.textContent = `${forecastCount} predictions`;
        }

        // Add forecast data to the "Emerging This Week" section
        const emergingCount = Math.min(forecastCount, 3);
        const emergingEl = document.getElementById('emerging-count');
        if (emergingEl) {
            emergingEl.textContent = emergingCount.toString();
        }
    }

    updateAnomaliesDisplay(data) {
        if (!data.anomalies) return;

        const anomalyCount = data.anomalies.length;
        const alertEl = document.getElementById('anomaly-count');
        if (alertEl) {
            alertEl.textContent = anomalyCount.toString();
        }

        // Update the Trend Radar with anomaly data
        const trendRadarEl = document.getElementById('trend-radar-alerts');
        if (trendRadarEl && anomalyCount > 0) {
            trendRadarEl.innerHTML = data.anomalies.slice(0, 3).map((anomaly, idx) => `
                <div class="flex items-start space-x-sm p-2 rounded bg-[#1C1C1F] border border-[#2A2A2F]">
                    <span class="material-symbols-outlined text-error text-[16px]">warning</span>
                    <div>
                        <p class="font-data-sm text-on-surface">Anomaly detected: SKU ${anomaly.sku_id || idx + 1}</p>
                        <p class="font-label-caps text-[#888896]">Date: ${anomaly.date || 'N/A'}</p>
                    </div>
                </div>
            `).join('');
        }
    }

    destroy() {
        if (this.refreshInterval) {
            clearInterval(this.refreshInterval);
        }
    }
}

// Initialize when DOM is ready
let dashboardIntegration = null;

if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', () => {
        dashboardIntegration = new DashboardIntegration();
        dashboardIntegration.init();
    });
} else {
    dashboardIntegration = new DashboardIntegration();
    dashboardIntegration.init();
}

// Export for global access
window.FMCGIntelAPI = FMCGIntelAPI;
window.dashboardIntegration = dashboardIntegration;
