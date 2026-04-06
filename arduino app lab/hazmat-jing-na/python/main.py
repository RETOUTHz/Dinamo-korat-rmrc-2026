import cv2
import base64
import time
import threading
import numpy as np
import csv
import os

from datetime import datetime, UTC
from arduino.app_utils import App
from arduino.app_bricks.web_ui import WebUI

ui = WebUI()

# -------------------------------
# CONFIG
# -------------------------------
FPS = 15
WIDTH = 480
HEIGHT = 270
JPEG_QUALITY = 40

COOLDOWN = 5
score_thresh = 20   # 🔥 ลดให้ติดง่ายขึ้น

# -------------------------------
# PATH
# -------------------------------
BASE_PATH = os.path.dirname(__file__)

TEMPLATE_DIR = "/app/templates" if os.path.exists("/app/templates") else os.path.join(BASE_PATH, "..", "templates")
BASE_DIR = "/app/hazmat_logs" if os.path.exists("/app/hazmat_logs") else os.path.join(BASE_PATH, "..", "hazmat_logs")

IMG_DIR = os.path.join(BASE_DIR, "images")
os.makedirs(IMG_DIR, exist_ok=True)

# -------------------------------
# VAR
# -------------------------------
last_seen = {}
scan_count = 0
detected_once = set()  # 🔥 เก็บตัวที่เคยเจอแล้ว

# -------------------------------
# ORB
# -------------------------------
orb = cv2.ORB_create(nfeatures=800)
bf = cv2.BFMatcher(cv2.NORM_HAMMING)

# -------------------------------
# LOAD TEMPLATES
# -------------------------------
templates = []

for file in os.listdir(TEMPLATE_DIR):
    if file.lower().endswith((".png", ".jpg", ".jpeg")):
        path = os.path.join(TEMPLATE_DIR, file)
        img = cv2.imread(path, 0)

        if img is None:
            continue

        img = cv2.resize(img, (200, 200))
        img = cv2.equalizeHist(img)

        kp, des = orb.detectAndCompute(img, None)

        if des is None or len(kp) < 30:
            continue

        print(file, "kp:", len(kp))

        templates.append({
            "name": file.split(".")[0],
            "img": img,
            "kp": kp,
            "des": des
        })

print(f"✅ Loaded {len(templates)} templates")

# -------------------------------
# CSV
# -------------------------------
csv_file = os.path.join(BASE_DIR, f"hazmat_{datetime.now(UTC).strftime('%Y-%m-%d')}.csv")

if not os.path.exists(csv_file):
    with open(csv_file, "w", newline="") as f:
        csv.writer(f).writerow(["timestamp", "label", "image"])

# -------------------------------
# SEND FRAME
# -------------------------------
def send_frame(frame, name):
    _, buffer = cv2.imencode(".jpg", frame, [int(cv2.IMWRITE_JPEG_QUALITY), JPEG_QUALITY])
    b64 = base64.b64encode(buffer).decode("utf-8")
    ui.send_message(name, b64)

# -------------------------------
# DETECT + DRAW (🔥 แก้แล้ว)
# -------------------------------
def detect_and_draw(frame):
    global scan_count

    gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
    gray = cv2.equalizeHist(gray)

    kp2, des2 = orb.detectAndCompute(gray, None)

    if des2 is None or len(kp2) < 20:
        return frame

    candidates_new = []
    candidates_old = []

    for t in templates:
        matches = bf.knnMatch(t["des"], des2, k=2)

        good = []
        for m, n in matches:
            if m.distance < 0.8 * n.distance:  # 🔥 หลวมขึ้น
                good.append(m)

        if len(good) < 8:
            continue

        src_pts = np.float32([t["kp"][m.queryIdx].pt for m in good]).reshape(-1,1,2)
        dst_pts = np.float32([kp2[m.trainIdx].pt for m in good]).reshape(-1,1,2)

        H, mask = cv2.findHomography(src_pts, dst_pts, cv2.RANSAC, 5.0)

        if H is None:
            continue

        inliers = int(np.sum(mask))
        ratio = inliers / len(good)

        if ratio < 0.5:
            continue

        h, w = t["img"].shape
        pts = np.float32([[0,0],[0,h],[w,h],[w,0]]).reshape(-1,1,2)
        dst = cv2.perspectiveTransform(pts, H)
        box = np.int32(dst)

        # 🔥 กัน box เพี้ยน
        h_frame, w_frame = frame.shape[:2]
        if np.any(box < 0) or np.any(box[:,:,0] > w_frame) or np.any(box[:,:,1] > h_frame):
            continue

        candidate = {
            "name": t["name"],
            "score": inliers,
            "box": box
        }

        if t["name"] not in detected_once:
            candidates_new.append(candidate)
        else:
            candidates_old.append(candidate)

    # 🔥 เลือกตัวที่ยังไม่เคยเจอก่อน
    best = None
    if candidates_new:
        best = max(candidates_new, key=lambda x: x["score"])
    elif candidates_old:
        best = max(candidates_old, key=lambda x: x["score"])

    if best is None:
        return frame

    best_name = best["name"]
    best_score = best["score"]
    best_box = best["box"]

    if best_score > score_thresh:
        cv2.polylines(frame, [best_box], True, (0,255,0), 2)

        x, y = best_box[0][0]
        cv2.putText(frame,
                    f"{best_name} ({best_score})",
                    (x, y - 10),
                    cv2.FONT_HERSHEY_SIMPLEX,
                    0.6,
                    (0,255,0),
                    2)

        now = time.time()
        if best_name not in last_seen or now - last_seen[best_name] > COOLDOWN:
            last_seen[best_name] = now
            scan_count += 1

            timestamp = datetime.now(UTC)
            img_name = f"{timestamp.strftime('%H%M%S')}_{scan_count}.jpg"

            cv2.imwrite(os.path.join(IMG_DIR, img_name), frame)

            with open(csv_file, "a", newline="") as f:
                csv.writer(f).writerow([timestamp.isoformat(), best_name, img_name])

            detected_once.add(best_name)  # 🔥 จำว่าเคยเจอแล้ว

            print(f"🔥 DETECTED: {best_name} ({best_score})")

    return frame

# -------------------------------
# CAMERA DETECT
# -------------------------------
def camera_detect(device, name):
    cap = cv2.VideoCapture(device)

    if not cap.isOpened():
        print(f"❌ เปิดไม่ได้: {device}")
        return

    print(f"✅ detect: {device}")

    while True:
        ret, frame = cap.read()
        if not ret:
            continue

        frame = detect_and_draw(frame)
        send_frame(frame, name)

# -------------------------------
# START THREAD
# -------------------------------
threading.Thread(target=camera_detect, args=("/dev/video0", "frame2"), daemon=True).start()

# -------------------------------
# RUN
# -------------------------------
App.run()