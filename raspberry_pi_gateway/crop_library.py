"""
AgriQion Smart Cold Storage System - Crop Storage Specifications Dataset
Provides recommended environmental parameters and alert thresholds for agricultural produce.
"""

from typing import Dict, Any, Optional

CROP_DATABASE: Dict[str, Dict[str, Any]] = {
    "potato": {
        "name": "Potato (Ware & Seed)",
        "category": "Tubers",
        "temp_min": 3.0,
        "temp_max": 8.0,
        "temp_optimal": 4.5,
        "rh_min": 90.0,
        "rh_max": 95.0,
        "rh_optimal": 93.0,
        "co2_max_ppm": 1500,
        "o2_min_pct": 18.0,
        "ethylene_max_ppm": 0.50,
        "shelf_life_days": 240,
        "chilling_injury_temp": 2.0,
        "notes": "Low temp prevents sprouting; preserve starch-sugar balance."
    },
    "tomato": {
        "name": "Tomato (Mature Green & Red)",
        "category": "Vegetable Fruits",
        "temp_min": 10.0,
        "temp_max": 15.0,
        "temp_optimal": 12.5,
        "rh_min": 85.0,
        "rh_max": 92.0,
        "rh_optimal": 90.0,
        "co2_max_ppm": 2000,
        "o2_min_pct": 3.0,
        "ethylene_max_ppm": 1.00,
        "shelf_life_days": 28,
        "chilling_injury_temp": 7.0,
        "notes": "Sensitive to chilling injury below 10°C; control ethylene during ripening."
    },
    "onion": {
        "name": "Onion (Cured Bulbs)",
        "category": "Bulbs",
        "temp_min": 0.0,
        "temp_max": 4.0,
        "temp_optimal": 1.0,
        "rh_min": 65.0,
        "rh_max": 75.0,
        "rh_optimal": 70.0,
        "co2_max_ppm": 3000,
        "o2_min_pct": 1.0,
        "ethylene_max_ppm": 0.10,
        "shelf_life_days": 180,
        "chilling_injury_temp": -1.5,
        "notes": "Requires low relative humidity (65-75%) to avoid neck rot and root growth."
    },
    "apple": {
        "name": "Apple (Controlled Atmosphere)",
        "category": "Pome Fruit",
        "temp_min": -0.5,
        "temp_max": 3.0,
        "temp_optimal": 0.5,
        "rh_min": 90.0,
        "rh_max": 95.0,
        "rh_optimal": 92.0,
        "co2_max_ppm": 1200,
        "o2_min_pct": 1.5,
        "ethylene_max_ppm": 0.05,
        "shelf_life_days": 270,
        "chilling_injury_temp": -1.5,
        "notes": "Extremely high ethylene producer; requires scrubbing & ULO (ultra low oxygen)."
    },
    "mango": {
        "name": "Mango (Fresh Harvest)",
        "category": "Tropical Fruit",
        "temp_min": 12.0,
        "temp_max": 14.0,
        "temp_optimal": 13.0,
        "rh_min": 85.0,
        "rh_max": 90.0,
        "rh_optimal": 88.0,
        "co2_max_ppm": 3000,
        "o2_min_pct": 5.0,
        "ethylene_max_ppm": 0.20,
        "shelf_life_days": 21,
        "chilling_injury_temp": 10.0,
        "notes": "High chilling sensitivity; skin browning occurs below 10°C."
    },
    "banana": {
        "name": "Banana (Green Unripe)",
        "category": "Tropical Fruit",
        "temp_min": 13.0,
        "temp_max": 15.0,
        "temp_optimal": 13.5,
        "rh_min": 90.0,
        "rh_max": 95.0,
        "rh_optimal": 93.0,
        "co2_max_ppm": 5000,
        "o2_min_pct": 2.0,
        "ethylene_max_ppm": 0.05,
        "shelf_life_days": 30,
        "chilling_injury_temp": 12.0,
        "notes": "Ethylene triggers rapid irreversible ripening; store strictly away from ripe fruit."
    },
    "flowers": {
        "name": "Cut Flowers (Roses / Carnations)",
        "category": "Floriculture",
        "temp_min": 0.5,
        "temp_max": 3.0,
        "temp_optimal": 1.5,
        "rh_min": 90.0,
        "rh_max": 98.0,
        "rh_optimal": 95.0,
        "co2_max_ppm": 800,
        "o2_min_pct": 15.0,
        "ethylene_max_ppm": 0.01,
        "shelf_life_days": 14,
        "chilling_injury_temp": 0.0,
        "notes": "Ultra-sensitive to ethylene gas; causes flower & petal drop."
    },
    "dairy": {
        "name": "Milk & Cheese Products",
        "category": "Dairy",
        "temp_min": 1.0,
        "temp_max": 4.0,
        "temp_optimal": 2.0,
        "rh_min": 80.0,
        "rh_max": 85.0,
        "rh_optimal": 82.0,
        "co2_max_ppm": 1000,
        "o2_min_pct": 20.0,
        "ethylene_max_ppm": 5.00,
        "shelf_life_days": 21,
        "chilling_injury_temp": -0.5,
        "notes": "Maintain strict cold chain below 4°C to suppress bacterial growth."
    }
}

def get_crop_profile(crop_key: str) -> Optional[Dict[str, Any]]:
    return CROP_DATABASE.get(crop_key.lower())
