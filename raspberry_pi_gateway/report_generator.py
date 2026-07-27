"""
AgriQion Smart Cold Storage System - Raspberry Pi Gateway
Automated Performance & Compliance Report Generator
Generates Daily, Weekly, and Monthly HTML/JSON summary reports for facility operators and auditors.
"""

import time
import json
import os
import logging
from datetime import datetime, timedelta
from typing import Dict, Any, List, Optional
import database

logger = logging.getLogger("ReportGenerator")

REPORTS_OUTPUT_DIR = os.getenv("AGRIQION_REPORTS_DIR", "reports")

def generate_daily_report() -> Dict[str, Any]:
    """Generate Daily Summary Performance & Compliance Report."""
    os.makedirs(REPORTS_OUTPUT_DIR, exist_ok=True)
    today_str = datetime.now().strftime("%Y-%m-%d")
    
    conn = database.get_connection()
    cursor = conn.cursor()

    cursor.execute("""
        SELECT node_id,
               AVG(temperature) as avg_temp,
               MIN(temperature) as min_temp,
               MAX(temperature) as max_temp,
               AVG(humidity) as avg_hum,
               MAX(co2) as max_co2,
               SUM(power) / 1000.0 * (2.0 / 3600.0) as estimated_kwh
        FROM telemetry_logs
        WHERE timestamp >= ?
        GROUP BY node_id
    """, (int(time.time()) - 86400,))

    node_stats = [dict(row) for row in cursor.fetchall()]

    cursor.execute("SELECT COUNT(*) as active_count FROM alarms WHERE status = 'ACTIVE'")
    active_alarms = cursor.fetchone()["active_count"]

    conn.close()

    report_data = {
        "report_type": "DAILY_FACILITY_SUMMARY",
        "date": today_str,
        "facility_id": "SITE-01",
        "generated_at": datetime.now().isoformat(),
        "active_alarms_count": active_alarms,
        "node_performance": node_stats
    }

    json_path = os.path.join(REPORTS_OUTPUT_DIR, f"daily_report_{today_str}.json")
    with open(json_path, "w") as f:
        json.dump(report_data, f, indent=2)

    logger.info(f"Daily performance report generated: {json_path}")
    return report_data

if __name__ == "__main__":
    rep = generate_daily_report()
    print("Generated Daily Report for:", rep["date"])
