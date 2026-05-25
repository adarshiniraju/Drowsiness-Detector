import cv2
import dlib
import numpy as np
from imutils import face_utils
from scipy.spatial import distance
import urllib.request
import serial
import time

# ============================================================
ESP32_CAM_URL ="http://172.25.146.134/jpg"

MOTOR_PORT = "COM8"
BAUD_RATE = 115200
DAT_FILE = r"C:\Users\adarshini_raju\Documents\Adarshini Raju\#Projects\Sensors Project\shape_predictor_68_face_landmarks.dat"
EAR_THRESHOLD = 0.25
CONSEC_FRAMES = 15  

# ============================================================

print("Loading face detector...")
detector  = dlib.get_frontal_face_detector()
predictor = dlib.shape_predictor(DAT_FILE)
print("Done!")

try:
    ser = serial.Serial(MOTOR_PORT, BAUD_RATE, timeout=1)
    time.sleep(2)
    print(f"Motor port connected: {MOTOR_PORT}")
except Exception as e:
    ser = None
    print(f"Motor port FAILED: {e}")

def send(cmd):
    if ser:
        ser.write(cmd)
        ser.flush()
        print(f">> SENT: {'STOP' if cmd == b'S' else 'GO'}")

# Wait for camera

print("Connecting to camera...")

connected = False

while not connected:
    try:
        r = urllib.request.urlopen(ESP32_CAM_URL, timeout=5)
        data = r.read()

        print("Received bytes:", len(data))  # DEBUG

        if len(data) > 1000:   # important change
            print("Camera OK!")
            connected = True

    except Exception as e:
        print("Waiting for camera...", e)

    time.sleep(1)

# Send GO 3 times to make sure car starts


(lStart, lEnd) = face_utils.FACIAL_LANDMARKS_IDXS["left_eye"]
(rStart, rEnd) = face_utils.FACIAL_LANDMARKS_IDXS["right_eye"]

def ear(eye):
    A = distance.euclidean(eye[1], eye[5])
    B = distance.euclidean(eye[2], eye[4])
    C = distance.euclidean(eye[0], eye[3])
    return (A + B) / (2.0 * C)

def get_frame():
    for _ in range(3):  # retry 3 times
        try:
            r = urllib.request.urlopen(ESP32_CAM_URL, timeout=3)
            arr = np.array(bytearray(r.read()), dtype=np.uint8)
            frame = cv2.imdecode(arr, cv2.IMREAD_COLOR)
            return frame
        except:
            time.sleep(0.2)
    return None

counter       = 0
stopped       = False
frame_count   = 0

print("Running! Press Q to quit.")

while True:
    frame = get_frame()
    if frame is None:
        print("No frame...")
        time.sleep(0.5)
        continue

    frame_count += 1
    frame  = cv2.rotate(frame, cv2.ROTATE_180)
    gray   = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY) if len(frame.shape) == 3 else frame
    faces  = detector(gray, 0)
    status = ""
    color  = (0, 255, 0)

    # ---- NO FACE = STOP immediately ----
    if len(faces) == 0:
        status  = "NO FACE — STOPPED!"
        color   = (0, 0, 255)
        counter = 0
        if not stopped:
            send(b'S')
            stopped = True

    else:
        face  = faces[0]
        shape = face_utils.shape_to_np(predictor(gray, face))
        left  = shape[lStart:lEnd]
        right = shape[rStart:rEnd]
        avg   = (ear(left) + ear(right)) / 2.0

        cv2.drawContours(frame, [cv2.convexHull(left)],  -1, (0,255,0), 1)
        cv2.drawContours(frame, [cv2.convexHull(right)], -1, (0,255,0), 1)
        cv2.putText(frame, f"EAR: {avg:.2f}", (10, 65),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.7, (255,255,0), 2)

        if avg < EAR_THRESHOLD:
            # ---- EYES CLOSED ----
            counter += 1
            status   = f"Eyes closing {counter}/{CONSEC_FRAMES}"
            color    = (0, 165, 255)

            if counter >= CONSEC_FRAMES:
                status = "DROWSY — STOPPED!"
                color  = (0, 0, 255)
                if not stopped:
                    send(b'S')
                    stopped = True

        else:
            # ---- EYES OPEN ----
            counter = 0
            status  = "Eyes Open — Safe  GO GO GO"
            color   = (0, 200, 0)
            stopped = False

            # Send GO every 5 frames to keep car running
            if frame_count % 5 == 0:
                send(b'G')

    cv2.putText(frame, status, (10, 30),
                cv2.FONT_HERSHEY_SIMPLEX, 0.8, color, 2)
    cv2.putText(frame, f"Frames: {frame_count}", (10, frame.shape[0]-10),
                cv2.FONT_HERSHEY_SIMPLEX, 0.5, (200,200,200), 1)

    cv2.imshow("Drowsiness Detector", frame)
    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

# Cleanup
send(b'S')
cv2.destroyAllWindows()
if ser:
    ser.close()
print("Done.")
