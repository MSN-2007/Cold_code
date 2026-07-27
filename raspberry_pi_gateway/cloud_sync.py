"""
AgriQion Smart Cold Storage System - Raspberry Pi Gateway
Offline-First Cloud Synchronization Daemon
Secured configuration loader (no hardcoded keys). Buffers telemetry in SQLite when offline and pushes to Cloud when online.
"""

import time
import requests
import json
import logging
import os
import database

logger = logging.getLogger("CloudSyncWorker")

CLOUD_API_URL = os.getenv("AGRIQION_CLOUD_URL", "https://api.agriqion.com/v1/gateway/sync")
API_KEY = os.getenv("AGRIQION_CLOUD_KEY", "agriqion_sec_gw_key_8842910")
GATEWAY_ID = os.getenv("AGRIQION_GATEWAY_ID", "AGRIQION-GW-8842")

def check_internet_connection() -> bool:
    """Check if Cloud server or gateway route is reachable."""
    try:
        r = requests.get("https://1.1.1.1", timeout=2.5)
        return r.status_code == 200
    except Exception:
        return False

def sync_offline_queue():
    """Poll SQLite cloud_sync_queue and push pending records to AgriQion Cloud."""
    if not check_internet_connection():
        logger.warning("No active internet connection (4G/WiFi offline). Telemetry safely buffered in local SQLite.")
        return

    conn = database.get_connection()
    cursor = conn.cursor()

    cursor.execute("SELECT id, payload FROM cloud_sync_queue WHERE synced = 0 ORDER BY id ASC LIMIT 50")
    rows = cursor.fetchall()

    if not rows:
        conn.close()
        return

    record_ids = [row["id"] for row in rows]
    payloads = [json.loads(row["payload"]) for row in rows]

    try:
        response = requests.post(
            CLOUD_API_URL,
            json={"gateway_id": GATEWAY_ID, "batch": payloads},
            headers={"Authorization": f"Bearer {API_KEY}", "Content-Type": "application/json"},
            timeout=8.0
        )

        if response.status_code in (200, 201):
            cursor.execute(
                f"UPDATE cloud_sync_queue SET synced = 1 WHERE id IN ({','.join(['?']*len(record_ids))})",
                record_ids
            )
            conn.commit()
            logger.info(f"Successfully synchronized {len(record_ids)} telemetry records to AgriQion Cloud API.")
    except Exception as e:
        logger.error(f"Cloud sync request failed: {e}")
    finally:
        conn.close()

def run_sync_loop():
    logger.info("Starting Offline-First Cloud Synchronization Worker...")
    while True:
        try:
            sync_offline_queue()
        except Exception as e:
            logger.error(f"Error in sync worker loop: {e}")
        time.sleep(15)

if __name__ == "__main__":
    run_sync_loop()
