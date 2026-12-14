
"""
ESP32-CAM Waste Sorting Classification Server

Classification:
1 = Red    (Can / Metal)
2 = White  (Paper)
3 = Blue   (plastic)
0 = Nothing
"""

import cv2
import numpy as np

from flask import Flask, request

app = Flask(__name__)

# Maximum incoming image size: 2 MB
app.config["MAX_CONTENT_LENGTH"] = 2 * 1024 * 1024

# ================= CONFIGURATION =================

MIN_AREA = 400

KERNEL = np.ones((3, 3), np.uint8)

# ================= COLOR DETECTION =================

def get_largest_area(mask):

    contours, _ = cv2.findContours(
        mask,
        cv2.RETR_EXTERNAL,
        cv2.CHAIN_APPROX_SIMPLE
    )

    if not contours:
        return 0

    return max(cv2.contourArea(cnt) for cnt in contours)


# ================= CLASSIFICATION =================

@app.route("/classify", methods=["POST"])
def classify_image():

    try:

        # Validate incoming data

        if not request.data:
            return "0", 400

        img_data = np.frombuffer(
            request.data,
            dtype=np.uint8
        )

        frame = cv2.imdecode(
            img_data,
            cv2.IMREAD_COLOR
        )

        cv2.imwrite("debug_latest.jpg", frame)

        if frame is None:
            return "0", 400

        # Reduce image noise

        frame = cv2.GaussianBlur(
            frame,
            (5, 5),
            0
        )

        # Convert BGR to HSV

        hsv = cv2.cvtColor(
            frame,
            cv2.COLOR_BGR2HSV
        )

        # ================= RED DETECTION =================

        lower_red1 = np.array([0, 90, 60])
        upper_red1 = np.array([10, 255, 255])

        lower_red2 = np.array([170, 90, 60])
        upper_red2 = np.array([180, 255, 255])

        mask_red = (
            cv2.inRange(hsv, lower_red1, upper_red1)
            |
            cv2.inRange(hsv, lower_red2, upper_red2)
        )

        # ================= WHITE DETECTION =================

        lower_white = np.array([0, 0, 0])
        upper_white = np.array([180, 255, 30])

        mask_white = cv2.inRange(
            hsv,
            lower_white,
            upper_white
        )

        # ================= BLUE DETECTION =================

        lower_blue = np.array([95, 90, 50])
        upper_blue = np.array([135, 255, 255])

        mask_blue = cv2.inRange(
            hsv,
            lower_blue,
            upper_blue
        )

        # ================= NOISE REMOV =================

        mask_red = cv2.morphologyEx(
            mask_red,
            cv2.MORPH_OPEN,
            KERNEL
        )

        mask_white = cv2.morphologyEx(
            mask_white,
            cv2.MORPH_OPEN,
            KERNEL
        )

        mask_blue = cv2.morphologyEx(
            mask_blue,
            cv2.MORPH_OPEN,
            KERNEL
        )

        # ================= AREA MEASUREMENT =================

        red_area = get_largest_area(mask_red)
        white_area = get_largest_area(mask_white)
        blue_area = get_largest_area(mask_blue)

        detected_areas = {
            1: red_area,
            2: white_area,
            3: blue_area
        }

        # Find the color with the largest contour

        classification = max(
            detected_areas,
            key=detected_areas.get
        )

        largest_area = detected_areas[classification]

        # ================= FINAL RESULT =================

        if largest_area > MIN_AREA:

            print(
                f"Classification: {classification} "
                f"| Area: {largest_area:.0f}"
            )

            return str(classification), 200, {
                "Content-Type": "text/plain"
            }

        print("No target detected.")

        return "0", 200, {
            "Content-Type": "text/plain"
        }

    except Exception:

        app.logger.exception("Image processing failed")

        return "0", 500


# ================= SERVER =================

if __name__ == "__main__":

    print("Waste Sorting Server Starting...")
    print("Listening on port 5000")

    app.run(
        host="0.0.0.0",
        port=5000,
        debug=False
    )
