import cv2
import time
import tensorflow as tf

# Create a named window to display the camera feed
cv2.namedWindow("camera", 1)

# URL or path to the video feed
video = "http://admin:admin@192.168.1.105:8081/"

# Open the video capture
capture = cv2.VideoCapture(video)

# Counter for saving frames as images
num = 0

# Load the pre-trained MobileNetV2 model
model = tf.keras.applications.MobileNetV2(weights='imagenet')

# Function to preprocess the image
def preprocess_image(image):
    # Resize image to the required input size of the model
    image = cv2.resize(image, (224, 224))
    # Preprocess the image
    image = tf.keras.applications.mobilenet_v2.preprocess_input(image)
    # Add an extra dimension to match the model's input shape
    image = tf.expand_dims(image, axis=0)
    return image

# Function to classify the image
def classify_image(image):
    # Preprocess the image
    preprocessed_image = preprocess_image(image)
    # Make predictions using the model
    predictions = model.predict(preprocessed_image)
    # Decode the predictions
    predicted_labels = tf.keras.applications.mobilenet_v2.decode_predictions(predictions, top=1)[0]
    # Return the label of the highest predicted class
    return predicted_labels[0][1]

while True:
    # Read a frame from the video capture
    success, img = capture.read()
    if not success:
        print('error')
        break

    # Get the height and width of the image
    (h, w) = img.shape[:2]
    # Calculate the center of the image
    center = (w // 2, h // 2)
    # Create a rotation matrix to rotate the image
    M = cv2.getRotationMatrix2D(center, -90, 1.0)
    # Apply the rotation to the image
    rotated = cv2.warpAffine(img, M, (w, h))

    # Process the rotated image
    processed_img = rotated
    # Classify the image using the pre-trained model
    classification = classify_image(processed_img)

    # Draw the classification label on the image
    cv2.putText(rotated, classification, (10, 30), cv2.FONT_HERSHEY_SIMPLEX, 1, (0, 255, 0), 2)

    # Display the image in the "camera" window
    cv2.imshow("camera", rotated)

    # Wait for a key press
    key = cv2.waitKey(10)
    # If the key is ESC, break the loop
    if key == 27:
        print("esc break...")
        break
    # If the key is SPACE, save the frame as an image
    if key == ord(' '):
        num = num + 1
        filename = "./img/frames_%s.jpg" % num
        cv2.imwrite(filename, img)

# Release the video capture
capture.release()
# Close the "camera" window
cv2.destroyWindow("camera")