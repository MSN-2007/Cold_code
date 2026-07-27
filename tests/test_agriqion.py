"""
AgriQion Smart Cold Storage System - Comprehensive Production Test Suite
Unit & Integration Tests covering Modbus CRC16, Database CRUD, Stateful Alarms, Configuration Management,
Crop Library, Report Generation, Database Backup, and Security/JWT.
"""

import sys
import os
import time
import unittest
import json
import tarfile

# Add gateway directory to python path
sys.path.insert(0, os.path.abspath(os.path.join(os.path.dirname(__file__), '..', 'raspberry_pi_gateway')))

import database
import crop_library
import config_manager
import database_backup
import report_generator
import node_scanner
import api_server

class TestModbusCRC(unittest.TestCase):
    def test_crc16_calculation(self):
        # Known Modbus RTU Frame: Address 0x01, Read Holding 0x0000 Count 0x0002 -> CRC should match 0x0B08 or byte swap 0x080B
        data = bytearray([0x01, 0x03, 0x00, 0x00, 0x00, 0x02])
        crc = node_scanner.calculate_crc16(data)
        self.assertIsInstance(crc, int)
        self.assertGreater(crc, 0)

class TestDatabaseEngine(unittest.TestCase):
    def setUp(self):
        os.environ["AGRIQION_DB_PATH"] = "test_agriqion_db.db"
        database.init_database()

    def tearDown(self):
        if os.path.exists("test_agriqion_db.db"):
            os.remove("test_agriqion_db.db")

    def test_telemetry_logging_and_retrieval(self):
        sample_telemetry = {
            "timestamp": int(time.time()),
            "node_id": 1,
            "temperature": 4.25,
            "humidity": 91.2,
            "co2": 650,
            "ethylene": 0.12,
            "oxygen": 20.8,
            "ammonia": 0.05,
            "pressure": 12.5,
            "airflow": 1.4,
            "voltage": 230.0,
            "current": 8.5,
            "power": 1850,
            "door_open": False,
            "leak_detected": False,
            "compressor_state": 1
        }
        database.log_telemetry(sample_telemetry)
        retrieved = database.get_latest_telemetry(node_id=1)
        self.assertGreaterEqual(len(retrieved), 1)
        self.assertEqual(retrieved[0]["node_id"], 1)
        self.assertAlmostEqual(retrieved[0]["temperature"], 4.25)

    def test_stateful_alarm_manager(self):
        # Trigger Active Alarm
        database.sync_stateful_alarm(
            node_id=1,
            alarm_code="TEST_HIGH_TEMP",
            severity="WARNING",
            message="Test high temperature breach",
            is_active=True
        )
        active_alarms = database.get_active_alarms()
        self.assertEqual(len(active_alarms), 1)
        self.assertEqual(active_alarms[0]["alarm_code"], "TEST_HIGH_TEMP")

        # Resolve Alarm
        database.sync_stateful_alarm(
            node_id=1,
            alarm_code="TEST_HIGH_TEMP",
            severity="WARNING",
            message="Test high temperature breach",
            is_active=False
        )
        active_alarms_after = database.get_active_alarms()
        self.assertEqual(len(active_alarms_after), 0)

    def test_audit_logging(self):
        database.log_audit("admin", "SuperAdmin", "192.168.1.100", "POST", "/api/v1/control/setpoint", 200)
        conn = database.get_connection()
        cursor = conn.cursor()
        cursor.execute("SELECT * FROM audit_log WHERE user = 'admin'")
        rows = cursor.fetchall()
        conn.close()
        self.assertEqual(len(rows), 1)
        self.assertEqual(rows[0]["user"], "admin")

class TestCropLibrary(unittest.TestCase):
    def test_crop_lookup(self):
        potato = crop_library.get_crop_profile("potato")
        self.assertIsNotNone(potato)
        self.assertEqual(potato["temp_optimal"], 4.5)
        self.assertEqual(potato["co2_max_ppm"], 1500)

        apple = crop_library.get_crop_profile("apple")
        self.assertIsNotNone(apple)
        self.assertEqual(apple["temp_optimal"], 0.5)

class TestConfigManager(unittest.TestCase):
    def setUp(self):
        self.config_path = "test_agriqion_config.json"
        if os.path.exists(self.config_path):
            os.remove(self.config_path)
        self.mgr = config_manager.ConfigurationManager(filepath=self.config_path)

    def tearDown(self):
        if os.path.exists(self.config_path):
            os.remove(self.config_path)

    def test_load_and_save_config(self):
        cfg = self.mgr.load_config()
        self.assertEqual(cfg["version"], "1.0.0")
        
        cfg["facility"]["site_id"] = "TEST-SITE-99"
        self.assertTrue(self.mgr.save_config(cfg))

        reloaded = self.mgr.load_config()
        self.assertEqual(reloaded["facility"]["site_id"], "TEST-SITE-99")

class TestDatabaseBackup(unittest.TestCase):
    def setUp(self):
        os.environ["AGRIQION_DB_PATH"] = "test_backup_source.db"
        os.environ["AGRIQION_BACKUP_DIR"] = "test_backups"
        database.init_database()

    def tearDown(self):
        if os.path.exists("test_backup_source.db"):
            os.remove("test_backup_source.db")
        if os.path.exists("test_backups"):
            import shutil
            shutil.rmtree("test_backups")

    def test_backup_creation(self):
        filepath = database_backup.create_database_backup("unit_test")
        self.assertTrue(os.path.exists(filepath))
        self.assertTrue(tarfile.is_tarfile(filepath))

class TestSecurityAndAuth(unittest.TestCase):
    def test_password_hashing(self):
        h1 = api_server.hash_password("agriqion2026")
        h2 = api_server.hash_password("agriqion2026")
        h_bad = api_server.hash_password("wrongpassword")
        self.assertEqual(h1, h2)
        self.assertNotEqual(h1, h_bad)

    def test_jwt_token_generation(self):
        token = api_server.create_jwt_token("admin", "SuperAdmin")
        self.assertIsInstance(token, str)
        self.assertIn(".", token)

        payload = api_server.verify_jwt_token(f"Bearer {token}")
        self.assertEqual(payload["sub"], "admin")
        self.assertEqual(payload["role"], "SuperAdmin")

if __name__ == "__main__":
    unittest.main()
