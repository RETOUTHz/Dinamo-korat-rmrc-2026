from datetime import datetime, UTC
from PIL import Image
from arduino.app_utils import App
from arduino.app_bricks.camera_code_detection import CameraCodeDetection, Detection, draw_bounding_box

import csv
import os
import time

# -------------------------------
# ตั้งค่าโฟลเดอร์
# -------------------------------
BASE_DIR = "qr_logs"
IMG_DIR = os.path.join(BASE_DIR, "images")

os.makedirs(BASE_DIR, exist_ok=True)
os.makedirs(IMG_DIR, exist_ok=True)

# -------------------------------
# ตัวแปร
# -------------------------------
last_seen = {}   # เก็บเวลา scan ล่าสุดของ code
scan_count = 0

COOLDOWN = 3

# -------------------------------
# CSV init
# -------------------------------
csv_file = os.path.join(BASE_DIR, f"qr_{datetime.now(UTC).strftime('%Y-%m-%d')}.csv")

if not os.path.exists(csv_file):
    with open(csv_file, mode="w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["timestamp", "type", "content", "image"])

# -------------------------------
# Callbacks
# -------------------------------
def on_code_detected(frame: Image, detection: Detection):
    global scan_count

    content = detection.content
    now = time.time()

    # กัน scan ซ้ำ
    if content in last_seen and now - last_seen[content] < COOLDOWN:
        return

    last_seen[content] = now
    scan_count += 1

    timestamp = datetime.now(UTC)
    timestamp_str = timestamp.isoformat()

    # -------------------------------
    # 💾 บันทึกรูป
    # -------------------------------
    frame = draw_bounding_box(frame, detection)

    frame = frame.resize((640, 360))
    img_name = f"{timestamp.strftime('%H%M%S')}_{scan_count}.jpg"
    img_path = os.path.join(IMG_DIR, img_name)
    frame.save(img_path, quality=70)

    # -------------------------------
    # 💾 CSV
    # -------------------------------
    with open(csv_file, mode="a", newline="") as f:
        writer = csv.writer(f)
        writer.writerow([timestamp_str, detection.type, content, img_name])

    # -------------------------------
    # 🖥️ LOG (🔥 แบบใหม่)
    # -------------------------------
    print("\n" + "="*30)
    print(f" DETECTED #{scan_count}")
    print(f" TIME  : {timestamp.strftime('%H:%M:%S')}")
    print(f" DATA  : {content}")
    print(f" IMAGE : {img_name}")
    print("="*30 + "\n")


def on_error(e: Exception):
    print(f"[ERROR] {str(e)}")

# -------------------------------
# Detector
# -------------------------------
detector = CameraCodeDetection()

detector.on_detect(on_code_detected)
detector.on_error(on_error)

# -------------------------------
# Run
# -------------------------------
App.run()