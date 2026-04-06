import cv2
import base64
import time
import threading

from arduino.app_utils import App
from arduino.app_bricks.web_ui import WebUI

ui = WebUI()
    
# -------------------------------
# CONFIG
# -------------------------------
FPS = 20
WIDTH = 480
HEIGHT = 270
JPEG_QUALITY = 40

# -------------------------------
# function ส่งภาพ (เร็ว)
# -------------------------------
def send_frame(frame, name):
    _, buffer = cv2.imencode(
        ".jpg", frame,
        [int(cv2.IMWRITE_JPEG_QUALITY), JPEG_QUALITY]
    )
    b64 = base64.b64encode(buffer).decode("utf-8")
    ui.send_message(name, b64)

# -------------------------------
# กล้อง thread
# -------------------------------
def camera_loop(device, name):
    cap = cv2.VideoCapture(device)

    cap.set(cv2.CAP_PROP_FRAME_WIDTH, WIDTH)
    cap.set(cv2.CAP_PROP_FRAME_HEIGHT, HEIGHT)
    cap.set(cv2.CAP_PROP_FPS, FPS)

    last = 0

    while True:
        ret, frame = cap.read()
        if not ret:
            continue

        now = time.time()
        if now - last < 1.0 / FPS:
            continue
        last = now

        send_frame(frame, name)

# -------------------------------
# start 2 กล้อง (แยก thread)
# -------------------------------
threading.Thread(target=camera_loop, args=("/dev/video0", "frame1"), daemon=True).start()
threading.Thread(target=camera_loop, args=("/dev/video2", "frame2"), daemon=True).start()

App.run()