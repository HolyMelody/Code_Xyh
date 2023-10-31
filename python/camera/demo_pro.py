import cv2
import time
import tensorflow as tf

cv2.namedWindow("camera", 1)
video = "http://admin:admin@192.168.1.103:8081/"

capture = cv2.VideoCapture(video)  # Default to the rear camera (index 0)
num = 0

model = tf.keras.applications.MobileNetV2(weights='imagenet')

def preprocess_image(image):
    image = cv2.resize(image, (224, 224))
    image = tf.keras.applications.mobilenet_v2.preprocess_input(image)
    image = tf.expand_dims(image, axis=0)
    return image

def classify_image(image):
    preprocessed_image = preprocess_image(image)
    predictions = model.predict(preprocessed_image)
    predicted_labels = tf.keras.applications.mobilenet_v2.decode_predictions(predictions, top=1)[0]
    return predicted_labels[0][1]

while True:
    success, img = capture.read()
    if not success:
        print('error')
        break

    (h, w) = img.shape[:2]
    center = (w // 2, h // 2)
    M = cv2.getRotationMatrix2D(center, -90, 1.0)
    rotated = cv2.warpAffine(img, M, (w, h))
    
    processed_img = rotated
    classification = classify_image(processed_img)
    
    cv2.putText(rotated, classification, (10, 30), cv2.FONT_HERSHEY_SIMPLEX, 1, (0, 255, 0), 2)
    cv2.imshow("camera", rotated)
    
    key = cv2.waitKey(10)
    if key == 27:
        print("esc break...")
        break
    if key == ord(' '):
        num = num + 1
        filename = "F:\\test\\frames_%s.jpg" % num
        cv2.imwrite(filename, img)

capture.release()
cv2.destroyWindow("camera")