"""
AgriQion Smart Cold Storage System - Raspberry Pi Gateway
Automated Database Backup Engine
Handles hourly, daily, and weekly SQLite database backups with compression and retention management.
"""

import os
import sys
import time
import shutil
import tarfile
import logging
from datetime import datetime

logging.basicConfig(level=logging.INFO, format="%(asctime)s [%(levelname)s] (BackupEngine) %(message)s")
logger = logging.getLogger("DatabaseBackup")

DB_FILE_PATH = "agriqion_gateway.db"
BACKUP_DIR   = "backups"
USB_BACKUP_DIR = "/media/usb/agriqion_backups"

def create_database_backup(backup_type: str = "daily") -> str:
    """Create a compressed .tar.gz snapshot of the AgriQion SQLite database."""
    db_path = os.getenv("AGRIQION_DB_PATH", DB_FILE_PATH)
    backup_dir = os.getenv("AGRIQION_BACKUP_DIR", BACKUP_DIR)

    if not os.path.exists(db_path):
        logger.error(f"Source database file {db_path} not found!")
        return ""

    os.makedirs(backup_dir, exist_ok=True)
    timestamp_str = datetime.now().strftime("%Y%m%d_%H%M%S")
    backup_filename = f"agriqion_db_{backup_type}_{timestamp_str}.tar.gz"
    backup_filepath = os.path.join(backup_dir, backup_filename)

    temp_db_copy = f"temp_{timestamp_str}.db"

    try:
        # Create safe online copy of SQLite file
        shutil.copy2(db_path, temp_db_copy)

        # Compress to .tar.gz archive
        with tarfile.open(backup_filepath, "w:gz") as tar:
            tar.add(temp_db_copy, arcname=os.path.basename(db_path))

        logger.info(f"Successfully created database backup: {backup_filepath}")

        # If USB mount point exists, copy snapshot to external media
        if os.path.exists(USB_BACKUP_DIR):
            os.makedirs(USB_BACKUP_DIR, exist_ok=True)
            usb_dest = os.path.join(USB_BACKUP_DIR, backup_filename)
            shutil.copy2(backup_filepath, usb_dest)
            logger.info(f"Copied backup snapshot to external USB media: {usb_dest}")

        return backup_filepath

    except Exception as e:
        logger.error(f"Failed to create database backup: {e}")
        return ""
    finally:
        if os.path.exists(temp_db_copy):
            os.remove(temp_db_copy)

def prune_old_backups(retention_days: int = 30):
    """Prune local backups older than retention threshold."""
    backup_dir = os.getenv("AGRIQION_BACKUP_DIR", BACKUP_DIR)
    if not os.path.exists(backup_dir):
        return

    now_ts = time.time()
    cutoff_ts = now_ts - (retention_days * 86400)

    for fname in os.listdir(backup_dir):
        fpath = os.path.join(backup_dir, fname)
        if os.path.isfile(fpath) and fname.startswith("agriqion_db_"):
            if os.path.getmtime(fpath) < cutoff_ts:
                os.remove(fpath)
                logger.info(f"Pruned expired backup file: {fname}")

def run_backup_daemon():
    logger.info("Starting Database Backup Daemon...")
    while True:
        try:
            create_database_backup("daily")
            prune_old_backups(retention_days=30)
        except Exception as e:
            logger.error(f"Error in backup loop: {e}")
        time.sleep(86400) # Execute daily backup

if __name__ == "__main__":
    create_database_backup("manual")
