#!/usr/bin/env python3
"""Mock API server for FMCG Intel frontend demonstration"""

from http.server import HTTPServer, SimpleHTTPRequestHandler
import json
from datetime import datetime, timedelta
import random
import threading
import os

# API endpoints
class MockAPIHandler(SimpleHTTPRequestHandler):
    def do_GET(self):
        # API Routes
        if self.path == '/api/health':
            self.send_json({"status": "ok", "service": "fmcg_intel", "mode": "server", "active_requests": 0})
            return
        
        if self.path == '/api/v1/health':
            self.send_json({"status": "ok", "service": "fmcg_intel", "mode": "server", "active_requests": 0})
            return
        
        if self.path.startswith('/api/forecast'):
            days = 7
            if 'days=' in self.path:
                try:
                    days = int(self.path.split('days=')[1].split('&')[0])
                except:
                    pass
            
            forecasts = []
            base_date = datetime.now()
            for i in range(days):
                date = base_date + timedelta(days=i)
                forecasts.append({
                    "sku_id": f"SKU-{random.randint(1000, 9999)}",
                    "date": date.strftime("%Y-%m-%d"),
                    "predicted_units": random.randint(50, 500),
                    "confidence_low": random.randint(40, 450),
                    "confidence_high": random.randint(60, 550)
                })
            
            self.send_json({"forecasts": forecasts})
            return
        
        if self.path == '/api/anomalies':
            anomalies = [
                {"index": 0, "sku_id": "SKU-4521", "date": "2026-05-05", "units": 892},
                {"index": 3, "sku_id": "SKU-7823", "date": "2026-05-02", "units": 45}
            ]
            self.send_json({"anomalies": anomalies})
            return
        
        if self.path == '/api/config':
            self.send_json({
                "db_path": "../data/fmcg.db",
                "api_port": 8080,
                "web_dir": "../web",
                "analytics": {"forecast_horizon_days": 14, "anomaly_z_threshold": 2.5}
            })
            return
        
        # Serve static files from fmcg_intel/web
        web_dir = os.path.join(os.path.dirname(__file__), 'fmcg_intel', 'web')
        if os.path.exists(os.path.join(web_dir, self.path.lstrip('/'))):
            self.path = '/fmcg_intel/web' + self.path
        
        return SimpleHTTPRequestHandler.do_GET(self)
    
    def do_POST(self):
        if self.path == '/api/config/reload':
            self.send_json({"status": "reloaded", "path": "../data/config.json"})
            return
        
        self.send_error(404)
    
    def do_OPTIONS(self):
        self.send_response(200)
        self.send_header('Access-Control-Allow-Origin', '*')
        self.send_header('Access-Control-Allow-Methods', 'GET, POST, OPTIONS')
        self.send_header('Access-Control-Allow-Headers', 'Content-Type')
        self.end_headers()
    
    def send_json(self, data):
        self.send_response(200)
        self.send_header('Content-Type', 'application/json')
        self.send_header('Access-Control-Allow-Origin', '*')
        self.end_headers()
        self.wfile.write(json.dumps(data).encode())
    
    def log_message(self, format, *args):
        print(f"[{datetime.now().strftime('%H:%M:%S')}] {args[0]}")

def run_server(port=8080):
    server = HTTPServer(('0.0.0.0', port), MockAPIHandler)
    print(f"""
╔════════════════════════════════════════════════════════╗
║  FMCG Intel Mock Server                                ║
╠════════════════════════════════════════════════════════╣
║  Frontend: http://localhost:{port}/                       ║
║  API Health: http://localhost:{port}/api/health          ║
╚════════════════════════════════════════════════════════╝
Press Ctrl+C to stop
""")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nServer stopped.")

if __name__ == '__main__':
    run_server()
