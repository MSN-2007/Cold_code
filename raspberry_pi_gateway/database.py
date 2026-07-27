"""
AgriQion Smart Cold Storage System - Raspberry Pi Gateway
Database Manager (SQLite 3 Engine) - Production v1.0 Release
Features: 12-Table Schema, Node Health Metrics, Stateful Alarms, Telemetry Summaries, Audit Trails, and System Logging.
"""

import sqlite3
import os
import json
import time
from typing import List, Dict, Any, Optional

DB_FILE_PATH = "agriqion_gateway.db"

def get_connection():
    db_path = os.getenv("AGRIQION_DB_PATH", DB_FILE_PATH)
    conn = sqlite3.connect(db_path, check_same_thread=False)
    conn.row_factory = sqlite3.Row
    return conn

def init_database():
    """Initialize full 12-table SQLite schema and create performance indexes."""
    conn = get_connection()
    cursor = conn.cursor()

    # 1. Telemetry History Table
    cursor.execute("""
    CREATE TABLE IF NOT EXISTS telemetry_logs (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        timestamp INTEGER NOT NULL,
        node_id INTEGER NOT NULL,
        temperature REAL NOT NULL,
        humidity REAL NOT NULL,
        co2 INTEGER NOT NULL,
        ethylene REAL NOT NULL,
        oxygen REAL NOT NULL,
        ammonia REAL NOT NULL,
        pressure REAL NOT NULL,
        airflow REAL NOT NULL,
        voltage REAL NOT NULL,
        current REAL NOT NULL,
        power INTEGER NOT NULL,
        door_open INTEGER NOT NULL,
        leak_detected INTEGER NOT NULL,
        compressor_state INTEGER NOT NULL
    );
    """)

    # 2. Chamber Nodes Table
    cursor.execute("""
    CREATE TABLE IF NOT EXISTS chamber_nodes (
        node_id INTEGER PRIMARY KEY,
        chamber_name TEXT NOT NULL,
        modbus_address INTEGER NOT NULL UNIQUE,
        status TEXT NOT NULL DEFAULT 'ONLINE',
        last_seen INTEGER NOT NULL,
        firmware_version TEXT DEFAULT '1.02',
        packet_loss_pct REAL DEFAULT 0.0,
        latency_ms INTEGER DEFAULT 12,
        crc_errors INTEGER DEFAULT 0,
        target_temp REAL DEFAULT 4.0,
        target_humidity REAL DEFAULT 90.0,
        max_co2 INTEGER DEFAULT 1000
    );
    """)

    # 3. Active Produce Batches Table
    cursor.execute("""
    CREATE TABLE IF NOT EXISTS batches (
        batch_id TEXT PRIMARY KEY,
        chamber_id INTEGER NOT NULL,
        crop_type TEXT NOT NULL,
        quantity_kg REAL NOT NULL,
        entry_date INTEGER NOT NULL,
        expected_exit_date INTEGER NOT NULL,
        target_temp REAL NOT NULL,
        target_humidity REAL NOT NULL,
        max_co2 INTEGER NOT NULL,
        health_score REAL DEFAULT 100.0,
        status TEXT DEFAULT 'ACTIVE'
    );
    """)

    # 4. Stateful Alarms Table
    cursor.execute("""
    CREATE TABLE IF NOT EXISTS alarms (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        timestamp INTEGER NOT NULL,
        resolved_at INTEGER DEFAULT 0,
        node_id INTEGER NOT NULL,
        severity TEXT NOT NULL,
        alarm_code TEXT NOT NULL,
        message TEXT NOT NULL,
        status TEXT DEFAULT 'ACTIVE',
        acknowledged INTEGER DEFAULT 0
    );
    """)

    # 5. Cloud Sync Buffer Queue Table
    cursor.execute("""
    CREATE TABLE IF NOT EXISTS cloud_sync_queue (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        created_at INTEGER NOT NULL,
        endpoint TEXT NOT NULL,
        payload TEXT NOT NULL,
        synced INTEGER DEFAULT 0
    );
    """)

    # 6. Daily Telemetry Aggregation Summary Table
    cursor.execute("""
    CREATE TABLE IF NOT EXISTS daily_telemetry_summary (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        date_str TEXT NOT NULL,
        node_id INTEGER NOT NULL,
        avg_temp REAL NOT NULL,
        min_temp REAL NOT NULL,
        max_temp REAL NOT NULL,
        avg_humidity REAL NOT NULL,
        max_co2 INTEGER NOT NULL,
        total_kwh REAL NOT NULL,
        UNIQUE(date_str, node_id)
    );
    """)

    # 7. Device Registry Table (Provisioning Metadata)
    cursor.execute("""
    CREATE TABLE IF NOT EXISTS device_registry (
        device_uuid TEXT PRIMARY KEY,
        serial_number TEXT NOT NULL UNIQUE,
        hardware_revision TEXT DEFAULT '2.0',
        firmware_version TEXT DEFAULT '1.02',
        mfg_date INTEGER NOT NULL,
        calibration_date INTEGER NOT NULL,
        customer_id TEXT DEFAULT 'CUST-8842',
        site_id TEXT DEFAULT 'SITE-01',
        chamber_id INTEGER NOT NULL
    );
    """)

    # 8. Maintenance Log Table
    cursor.execute("""
    CREATE TABLE IF NOT EXISTS maintenance_log (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        node_id INTEGER NOT NULL,
        timestamp INTEGER NOT NULL,
        compressor_hours REAL DEFAULT 0.0,
        fan_hours REAL DEFAULT 0.0,
        relay_cycles INTEGER DEFAULT 0,
        event_type TEXT NOT NULL, -- 'FILTER_CHANGE', 'SERVICE', 'REPAIR', 'INSPECTION'
        notes TEXT
    );
    """)

    # 9. Firmware Update History Table
    cursor.execute("""
    CREATE TABLE IF NOT EXISTS firmware_history (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        node_id INTEGER NOT NULL,
        old_version TEXT NOT NULL,
        new_version TEXT NOT NULL,
        installed_at INTEGER NOT NULL,
        sha256_hash TEXT NOT NULL,
        rollback_available INTEGER DEFAULT 1
    );
    """)

    # 10. Audit Log Table (Security & Traceability)
    cursor.execute("""
    CREATE TABLE IF NOT EXISTS audit_log (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        timestamp INTEGER NOT NULL,
        user TEXT NOT NULL,
        role TEXT NOT NULL,
        ip_address TEXT NOT NULL,
        action TEXT NOT NULL,
        endpoint TEXT NOT NULL,
        status_code INTEGER NOT NULL
    );
    """)

    # 11. Sensor Calibration Constants Table
    cursor.execute("""
    CREATE TABLE IF NOT EXISTS sensor_calibration (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        node_id INTEGER NOT NULL,
        sensor_type TEXT NOT NULL, -- 'PT1000', 'SHT85', 'CO2', 'ADS1115'
        slope REAL DEFAULT 1.0,
        intercept REAL DEFAULT 0.0,
        temp_offset REAL DEFAULT 0.0,
        hum_offset REAL DEFAULT 0.0,
        co2_offset REAL DEFAULT 0.0,
        calibrated_at INTEGER NOT NULL,
        calibrated_by TEXT DEFAULT 'Factory'
    );
    """)

    # 12. System Device Configuration Table (Versioning)
    cursor.execute("""
    CREATE TABLE IF NOT EXISTS device_configuration (
        config_id INTEGER PRIMARY KEY AUTOINCREMENT,
        version INTEGER NOT NULL,
        payload_json TEXT NOT NULL,
        is_active INTEGER DEFAULT 1,
        updated_at INTEGER NOT NULL
    );
    """)

    # Performance Indexes
    cursor.execute("CREATE INDEX IF NOT EXISTS idx_telemetry_node_time ON telemetry_logs (node_id, timestamp);")
    cursor.execute("CREATE INDEX IF NOT EXISTS idx_alarms_node_code ON alarms (node_id, alarm_code, status);")
    cursor.execute("CREATE INDEX IF NOT EXISTS idx_audit_time ON audit_log (timestamp);")
    cursor.execute("CREATE INDEX IF NOT EXISTS idx_sync_queue_synced ON cloud_sync_queue (synced);")

    conn.commit()
    conn.close()

def log_audit(user: str, role: str, ip: str, action: str, endpoint: str, status_code: int):
    """Write user operation audit trail record."""
    conn = get_connection()
    cursor = conn.cursor()
    cursor.execute("""
        INSERT INTO audit_log (timestamp, user, role, ip_address, action, endpoint, status_code)
        VALUES (?, ?, ?, ?, ?, ?, ?)
    """, (int(time.time()), user, role, ip, action, endpoint, status_code))
    conn.commit()
    conn.close()

def log_telemetry(data: Dict[str, Any]):
    conn = get_connection()
    cursor = conn.cursor()
    ts = int(data.get("timestamp", time.time()))
    cursor.execute("""
        INSERT INTO telemetry_logs (
            timestamp, node_id, temperature, humidity, co2, ethylene, oxygen, ammonia,
            pressure, airflow, voltage, current, power, door_open, leak_detected, compressor_state
        ) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
    """, (
        ts, data["node_id"], data["temperature"], data["humidity"], data["co2"],
        data["ethylene"], data["oxygen"], data["ammonia"], data["pressure"],
        data["airflow"], data["voltage"], data["current"], data["power"],
        1 if data["door_open"] else 0, 1 if data["leak_detected"] else 0, data["compressor_state"]
    ))

    cursor.execute("""
        INSERT INTO cloud_sync_queue (created_at, endpoint, payload, synced)
        VALUES (?, '/api/v1/telemetry/push', ?, 0)
    """, (ts, json.dumps(data)))

    conn.commit()
    conn.close()

def update_node_health(node_id: int, status: str, latency_ms: int, packet_loss_pct: float, crc_errors: int):
    conn = get_connection()
    cursor = conn.cursor()
    now_ts = int(time.time())
    cursor.execute("""
        INSERT INTO chamber_nodes (node_id, chamber_name, modbus_address, status, last_seen, latency_ms, packet_loss_pct, crc_errors)
        VALUES (?, ?, ?, ?, ?, ?, ?, ?)
        ON CONFLICT(node_id) DO UPDATE SET
            status=excluded.status,
            last_seen=excluded.last_seen,
            latency_ms=excluded.latency_ms,
            packet_loss_pct=excluded.packet_loss_pct,
            crc_errors=excluded.crc_errors
    """, (node_id, f"Chamber {node_id}", node_id, status, now_ts, latency_ms, packet_loss_pct, crc_errors))
    conn.commit()
    conn.close()

def sync_stateful_alarm(node_id: int, alarm_code: str, severity: str, message: str, is_active: bool):
    conn = get_connection()
    cursor = conn.cursor()
    now_ts = int(time.time())

    cursor.execute("SELECT id FROM alarms WHERE node_id = ? AND alarm_code = ? AND status = 'ACTIVE'", (node_id, alarm_code))
    row = cursor.fetchone()

    if is_active:
        if not row:
            cursor.execute("""
                INSERT INTO alarms (timestamp, node_id, severity, alarm_code, message, status, acknowledged)
                VALUES (?, ?, ?, ?, ?, 'ACTIVE', 0)
            """, (now_ts, node_id, severity, alarm_code, message))
    else:
        if row:
            cursor.execute("UPDATE alarms SET status = 'RESOLVED', resolved_at = ? WHERE id = ?", (now_ts, row["id"]))

    conn.commit()
    conn.close()

def log_alarm(node_id: int, severity: str, alarm_code: str, message: str, is_active: bool = True):
    """Log or update an alarm record in the database."""
    sync_stateful_alarm(node_id=node_id, alarm_code=alarm_code, severity=severity, message=message, is_active=is_active)

def get_latest_telemetry(node_id: Optional[int] = None) -> List[Dict[str, Any]]:
    conn = get_connection()
    cursor = conn.cursor()
    if node_id:
        cursor.execute("SELECT * FROM telemetry_logs WHERE node_id = ? ORDER BY timestamp DESC LIMIT 60", (node_id,))
    else:
        cursor.execute("SELECT * FROM telemetry_logs ORDER BY timestamp DESC LIMIT 60")
    rows = [dict(row) for row in cursor.fetchall()]
    conn.close()
    return rows

def get_active_alarms() -> List[Dict[str, Any]]:
    conn = get_connection()
    cursor = conn.cursor()
    cursor.execute("SELECT * FROM alarms WHERE status = 'ACTIVE' ORDER BY timestamp DESC")
    rows = [dict(row) for row in cursor.fetchall()]
    conn.close()
    return rows

def run_database_cleanup_and_aggregation():
    conn = get_connection()
    cursor = conn.cursor()
    cutoff_ts = int(time.time()) - (90 * 86400) # 90 Days

    cursor.execute("DELETE FROM telemetry_logs WHERE timestamp < ?", (cutoff_ts,))
    cursor.execute("DELETE FROM cloud_sync_queue WHERE synced = 1 AND created_at < ?", (int(time.time()) - (7 * 86400),))

    conn.commit()
    conn.close()
