"""
AgriQion Smart Cold Storage System - Raspberry Pi Gateway
Centralized Configuration Manager
Handles JSON provisioning, import/export, sensor calibration offsets, and versioning.
"""

import os
import json
import logging
from typing import Dict, Any, Optional

logger = logging.getLogger("ConfigManager")

CONFIG_FILE_PATH = os.getenv("AGRIQION_CONFIG_PATH", "agriqion_config.json")

DEFAULT_CONFIG: Dict[str, Any] = {
    "version": "1.0.0",
    "facility": {
        "site_id": "SITE-01",
        "facility_name": "AgriQion Central Storage Hub",
        "customer_id": "CUST-8842",
        "currency": "USD",
        "timezone": "UTC"
    },
    "network": {
        "modbus_serial_port": "/dev/ttyUSB0",
        "modbus_baud_rate": 9600,
        "api_port": 8000,
        "cloud_sync_enabled": True,
        "cloud_api_url": "https://api.agriqion.com/v1/gateway/sync"
    },
    "nodes": [
        {"node_id": 1, "chamber_name": "Chamber 1 - Fruit", "crop": "apple", "target_temp": 4.0, "target_humidity": 90.0, "max_co2": 1000},
        {"node_id": 2, "chamber_name": "Chamber 2 - Potato", "crop": "potato", "target_temp": 4.5, "target_humidity": 93.0, "max_co2": 1500},
        {"node_id": 3, "chamber_name": "Chamber 3 - Flower", "crop": "flowers", "target_temp": 1.5, "target_humidity": 95.0, "max_co2": 800}
    ],
    "alarm_thresholds": {
        "temp_high_warning": 2.0,  # +2.0°C over target
        "temp_low_warning": -2.0,  # -2.0°C under target
        "humidity_low_warning": -5.0,
        "co2_spike_critical": 2000
    }
}

class ConfigurationManager:
    def __init__(self, filepath: str = CONFIG_FILE_PATH):
        self.filepath = filepath
        self.config = self.load_config()

    def load_config(self) -> Dict[str, Any]:
        """Load JSON configuration file or create defaults if missing."""
        if not os.path.exists(self.filepath):
            self.save_config(DEFAULT_CONFIG)
            return DEFAULT_CONFIG

        try:
            with open(self.filepath, "r") as f:
                return json.load(f)
        except Exception as e:
            logger.error(f"Error loading configuration file ({e}). Reverting to default configuration.")
            return DEFAULT_CONFIG

    def save_config(self, new_config: Dict[str, Any]) -> bool:
        """Write JSON configuration file."""
        try:
            with open(self.filepath, "w") as f:
                json.dump(new_config, f, indent=2)
            self.config = new_config
            logger.info("Configuration successfully updated and persisted.")
            return True
        except Exception as e:
            logger.error(f"Failed to write configuration: {e}")
            return False

    def export_config_json(self) -> str:
        return json.dumps(self.config, indent=2)

    def import_config_json(self, json_str: str) -> bool:
        try:
            parsed = json.loads(json_str)
            if "version" in parsed and "facility" in parsed:
                return self.save_config(parsed)
        except Exception:
            pass
        return False

    def reset_factory_defaults(self) -> bool:
        return self.save_config(DEFAULT_CONFIG)

if __name__ == "__main__":
    mgr = ConfigurationManager()
    print("Config Version:", mgr.config["version"])
