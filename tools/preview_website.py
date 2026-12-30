"""Loopback-only website preview. All state is simulated in memory; no device access."""
import argparse
import copy
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import ipaddress
import json
from pathlib import Path
import threading
import time
from urllib.parse import parse_qs, urlparse

PAGE = Path(__file__).resolve().parents[1] / "components/alphaess_gateway/gateway.html"
TOKEN = "alphaess-preview-only"


class Preview:
    def __init__(self):
        self.lock = threading.RLock()
        self.scenario = "ready"
        self.config = {"schema": 8, "acthor_http": True, "revision": 1, "name": "AlphaESS2MQTT Vorschau", "poll_seconds": 5,
                       "wifi_configured": True, "wifi": [{"ssid": "Labor-WLAN", "password_set": True, "open": False},
                                                         {"ssid": "", "password_set": False, "open": False}],
                       "alphaess": {"host": "192.0.2.10", "port": 502, "unit_id": 85, "via_proxy": False},
                       "acthor": {"host": "192.0.2.20", "port": 80, "unit_id": 1, "via_proxy": False}}
        self.config["pv_meter_mode"] = 0
        self.config["proxy"] = dict(enabled=True, port=502, client_ip="192.0.2.20")
        self.config["mqtt"] = dict(enabled=False, host="", port=8883, tls=True, username="", password_set=False,
                                   interval=30, boiler_relay=0, alpha_base="", acthor_base="", acthor_topic="", status_base="")
        self.config["mqtt"]["routes"] = [{"id": key, "enabled": False, "topic": ""} for key in ['alphaess.grid_register_raw', 'alphaess.grid_power', 'alphaess.grid_import_energy', 'alphaess.grid_export_energy', 'alphaess.battery_soc', 'alphaess.battery_status', 'alphaess.battery_power', 'alphaess.battery_charge_energy', 'alphaess.battery_discharge_energy', 'alphaess.inverter_power', 'alphaess.pv1_power', 'alphaess.pv2_power', 'alphaess.pv3_power', 'alphaess.pv_meter_power', 'alphaess.inverter_pv_energy', 'alphaess.inverter_mode', 'alphaess.system_pv_energy', 'alphaess.system_fault', 'alphaess.pv_dc_power', 'alphaess.pv_total_power', 'alphaess.house_power', 'alphaess.pv4_power', 'alphaess.grid_import_power', 'alphaess.grid_export_power', 'alphaess.battery_charge_power', 'alphaess.battery_discharge_power', 'alphaess.pv_energy_today', 'alphaess.grid_import_energy_today', 'alphaess.grid_export_energy_today', 'alphaess.battery_charge_energy_today', 'alphaess.battery_discharge_energy_today', 'alphaess.house_energy_today', 'acthor.status_code', 'acthor.relay_state', 'acthor.load_state', 'acthor.power', 'acthor.solar_share', 'acthor.grid_share', 'acthor.boiler_power', 'acthor.puffer_power', 'acthor.boiler_energy_today', 'acthor.puffer_energy_today', 'acthor.oxolon_json', 'acthor.boiler_solar_energy_today', 'acthor.boiler_grid_energy_today', 'acthor.puffer_solar_energy_today', 'acthor.puffer_grid_energy_today']]
        self.mqtt_password = ""
        self.current = "0.1.11"
        self.latest = ""
        self.install_started = None
        self.restart_until = 0
        self.started = time.monotonic() - 3600
        self.scan_started = 0
        self.passwords = ["preview-example-password", ""]

    def status(self):
        configured = self.scenario != "empty"
        fresh = self.scenario not in ("stale", "offline", "empty")
        devices = []
        for key, name, values in (("alphaess", "AlphaESS", {"grid_register_raw": 754, "grid_power": -350, "battery_soc": 62.5, "battery_power": 0,
                                     "battery_status": 257, "inverter_power": 1450, "pv1_power": 1000, "pv2_power": 650,
                                     "pv3_power": 0, "pv_dc_power": 1650, "pv_meter_power": 0, "pv_total_power": None,
                                     "house_power": None, "grid_import_energy": 1234.56, "grid_export_energy": 2345.67,
                                     "battery_charge_energy": 345.6, "battery_discharge_energy": 456.7,
                                     "inverter_pv_energy": 5678.9, "system_pv_energy": 6789.0, "inverter_mode": 1,
                                     "system_fault": 0, "pv4_power": 0,
                                     "grid_import_power": 0, "grid_export_power": 350,
                                     "battery_charge_power": 0, "battery_discharge_power": 0,
                                     "pv_energy_today": 2.4, "house_energy_today": 4.1,
                                     "grid_import_energy_today": 1.8, "grid_export_energy_today": .1,
                                     "battery_charge_energy_today": .2, "battery_discharge_energy_today": .2}),
                                  ("acthor", "AC-THOR 9s", {"status_code": 9, "relay_state": 0,
                                   "load_state": 1, "power": 1240, "solar_share": 1240, "grid_share": 0})):
            if key == "alphaess" and self.config["pv_meter_mode"]:
                values["house_power"] = 1100
                values["pv_total_power"] = 1650
            if key=='alphaess' and not self.config['pv_meter_mode']:
                values['house_energy_today']=None
            endpoint = self.config[key]
            devices.append(dict(endpoint, protocol="http" if key=="acthor" and self.config["acthor_http"] else "modbus", id=key, name=name, configured=configured, fresh=fresh,
                                complete=fresh, active_load="Boiler" if key=="acthor" else "", quality={k: {"valid": fresh and v is not None, "age_seconds": 2 if fresh and v is not None else 245 if configured and v is not None else None} for k, v in values.items()}, connected=fresh, message="Lesezyklus erfolgreich" if fresh else "Nicht eingerichtet" if not configured else "Zeitbudget überschritten",
                                attempts=420, successes=418, failures=2, duration_ms=24,
                                age_seconds=2 if fresh else 245 if configured else None, exception=0,
                                values=values if configured else {k: None for k in values}))
        for device in devices:
            if device['id']=='alphaess':
                for key,q in device['quality'].items():
                    if key.endswith('_energy_today'):
                        q['day_complete']=False
                        q['method']='counter_balance' if key=='house_energy_today' else 'counter_delta'
        return {"alphaess_energy": {"day": 20261227, "known": 63, "complete_mask": 0, "wallbox_available": False}, "preview": True, "name": self.config["name"], "revision": self.config["revision"], "csrf": TOKEN,
                "device_id": "ALPHAESS-PREVIEW", "uptime_seconds": int(time.monotonic() - self.started),
                "restarting": time.monotonic() < self.restart_until, "paused": self.install_started is not None,
                "boot_message": "", "poll_seconds": self.config["poll_seconds"],
                "wifi_connected": self.scenario != "offline", "wifi_ssid": "Labor-WLAN", "ip": "192.0.2.30",
                "rssi": -54, "ap_ssid": "AlphaESS2MQTT-PREVIEW", "heap_free": 145600, "heap_minimum": 131800,
                "features": {"mqtt": True, "internal_proxy": True}, "devices": devices,
                "proxy": {"enabled": self.config["proxy"]["enabled"], "listening": self.config["proxy"]["enabled"] and self.scenario != "offline",
                          "ip": "192.0.2.30", "port": self.config["proxy"]["port"], "client_ip": self.config["proxy"]["client_ip"],
                          "clients": 1 if self.config["proxy"]["enabled"] else 0, "requests": 42, "forwarded": 42, "blocked": 3, "errors": 0, "timeouts": 0,
                          "upstream_connections": 1, "message": "Simulation: bereit; nur FC03" if self.config["proxy"]["enabled"] else "Deaktiviert; direkter oder externer Zugriff"},
                "mqtt": {"enabled": self.config["mqtt"]["enabled"], "connected": self.config["mqtt"]["enabled"],
                         "message": "Simulation: verbunden" if self.config["mqtt"]["enabled"] else "Deaktiviert", "queued": 0, "dropped": 0},
                "acthor_energy": {"day": 20261230, "known": True, "complete": False, "boiler": .2, "puffer": 1.4, "save_failed": False,
                                  "solar": {"day": 20261230, "known": True, "complete": False, "boiler": .1, "puffer": .9},
                                  "grid": {"day": 20261230, "known": True, "complete": False, "boiler": .1, "puffer": .5}}}

    def firmware(self):
        progress = 0
        if self.install_started is not None:
            elapsed = time.monotonic() - self.install_started
            progress = min(100, elapsed * 35)
            if elapsed >= 3:
                self.current = self.latest
                self.install_started = None
                self.started = time.monotonic()
        installing = self.install_started is not None
        available = bool(self.latest and self.latest != self.current)
        return {"enabled": True, "current": self.current, "latest": self.latest, "channel": "stable",
                "profile": "esp32-4mb-v1", "device": "ALPHAESS-PREVIEW", "failed": False, "checking": False,
                "installing": installing, "can_install": available and not installing,
                "can_check": not installing and self.scenario != "offline", "progress": progress,
                "reason": "" if available else "Kein Update verfügbar",
                "message": "Simulation: Installation läuft" if installing else "Simulation: Firmwareangebot verfügbar" if available else "Vorschau bereit · Updateprüfung kann simuliert werden"}

    def save(self, body):
        if body.get("revision") != self.config["revision"]:
            return 409, {"error": "Einrichtungsstand geändert; neu laden"}
        try:
            if body["schema"] != 8 or not 5 <= body["poll_seconds"] <= 300 or not body["name"].strip():
                raise ValueError()
            for key in ("alphaess", "acthor"):
                endpoint = body[key]
                ipaddress.IPv4Address(endpoint["host"])
                if not 1 <= endpoint["port"] <= 65535 or not 1 <= endpoint["unit_id"] <= 247:
                    raise ValueError()
            if len(body["wifi"]) != 2:
                raise ValueError()
            next_config = copy.deepcopy(body)
            passwords = list(self.passwords)
            for index, network in enumerate(next_config["wifi"]):
                ssid, password = network["ssid"], network.pop("password", "")
                if not ssid or network["open"]:
                    if password:
                        raise ValueError()
                    passwords[index] = ""
                elif password:
                    if not 8 <= len(password.encode()) <= 63:
                        raise ValueError()
                    passwords[index] = password
                elif ssid != self.config["wifi"][index]["ssid"] or not passwords[index]:
                    raise ValueError()
                network["password_set"] = bool(passwords[index])
            mqtt = next_config["mqtt"]
            mqtt["alpha_base"] = mqtt["alpha_base"].rstrip("/")
            mqtt["acthor_base"] = mqtt["acthor_base"].rstrip("/")
            mqtt_password = self.mqtt_password
            password = mqtt.pop("password", "")
            clear = mqtt.pop("clear_password", False)
            if clear and password:
                raise ValueError()
            same = all(mqtt[k] == self.config["mqtt"][k] for k in ("host", "port", "tls", "username"))
            if clear:
                mqtt_password = ""
            elif password:
                mqtt_password = password
            elif not same and mqtt_password:
                raise ValueError()
            mqtt["password_set"] = bool(mqtt_password)
            next_config["revision"] += 1
        except (KeyError, ValueError, TypeError):
            return 400, {"error": "Einrichtung unvollständig oder ungültig"}
        self.config = next_config
        self.passwords = passwords
        self.mqtt_password = mqtt_password
        self.restart_until = time.monotonic() + 2
        return 200, {"saved": True, "restarting": True}


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *_):
        pass

    def send_json(self, status, body):
        content = json.dumps(body, ensure_ascii=False).encode()
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(content)))
        self.end_headers()
        self.wfile.write(content)

    def do_GET(self):
        path = urlparse(self.path)
        state = self.server.preview
        with state.lock:
            if path.path in ("/", "/gateway/", "/gateway"):
                scenario = parse_qs(path.query).get("scenario", ["ready"])[0]
                if scenario in ("ready", "stale", "offline", "empty", "disconnected"):
                    state.scenario = scenario
                content = PAGE.read_bytes()
                self.send_response(200)
                self.send_header("Content-Type", "text/html; charset=utf-8")
                self.send_header("Content-Length", str(len(content)))
                self.end_headers()
                self.wfile.write(content)
                return
            if path.path in ("/gateway/favicon.svg", "/gateway/apple-touch-icon.png"):
                icon = PAGE.parent / "icons" / path.path.rsplit("/", 1)[-1]
                content = icon.read_bytes()
                self.send_response(200)
                self.send_header("Content-Type", "image/svg+xml" if icon.suffix == ".svg" else "image/png")
                self.send_header("Content-Length", str(len(content)))
                self.end_headers()
                self.wfile.write(content)
                return
            if state.scenario == "disconnected":
                return self.send_json(503, {"error": "Simulierter Verbindungsabbruch"})
            if path.path == "/gateway/api/wifi/scan":
                return self.send_json(200, {"scanning": time.monotonic() - state.scan_started < 1, "error": "", "networks": [{"ssid": "Labor-WLAN", "rssi": -44, "secured": True}, {"ssid": "Gastnetz", "rssi": -63, "secured": False}]})
            if path.path == "/gateway/api/status":
                return self.send_json(200, state.status())
            if path.path == "/gateway/api/config":
                return self.send_json(200, state.config)
            if path.path == "/gateway/api/firmware":
                return self.send_json(200, state.firmware())
            return self.send_json(404, {"error": "Nicht gefunden"})

    def do_POST(self):
        state = self.server.preview
        if self.headers.get("Origin") != "http://" + self.headers.get("Host", "") or self.headers.get("X-Gateway-Token") != TOKEN:
            return self.send_json(403, {"error": "Origin oder Token ungültig"})
        try:
            length = int(self.headers.get("Content-Length", "0"))
            if not 0 < length <= 16384 or not self.headers.get("Content-Type", "").startswith("application/json"):
                raise ValueError()
            body = json.loads(self.rfile.read(length))
            if not isinstance(body, dict):
                raise ValueError()
        except (ValueError, json.JSONDecodeError):
            return self.send_json(400, {"error": "JSON erforderlich"})
        with state.lock:
            if self.path == "/gateway/api/wifi/scan" and body == {}:
                state.scan_started = time.monotonic()
                return self.send_json(202, {"accepted": True})
            if self.path == "/gateway/api/config":
                return self.send_json(*state.save(body))
            if self.path == "/gateway/api/poll" and body == {}:
                return self.send_json(202, {"accepted": True})
            if self.path == "/gateway/api/firmware/check" and body == {}:
                state.latest = "0.1.1"
                return self.send_json(202, {"accepted": True})
            if self.path == "/gateway/api/firmware/install" and set(body) == {"version", "confirm"} and body["confirm"] is True and body["version"] == state.latest and state.firmware()["can_install"]:
                state.install_started = time.monotonic()
                return self.send_json(202, {"accepted": True})
            return self.send_json(409, {"error": "Vorgang in dieser Vorschau nicht freigegeben"})


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=8766)
    args = parser.parse_args()
    server = ThreadingHTTPServer(("127.0.0.1", args.port), Handler)
    server.preview = Preview()
    print(f"Simulated website only: http://127.0.0.1:{args.port}/", flush=True)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        server.server_close()
