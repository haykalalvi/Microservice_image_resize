# Image Resize Microservice

A C++ HTTP microservice built with libasyik that accepts a JPEG image
as base64-encoded JSON, resizes it to the requested dimensions, and
returns the resized image as base64-encoded JSON.

## Tech Stack

- **C++17** — modern idioms (RAII, smart pointers, exceptions)
- **libasyik** — Nodeflux's async HTTP framework (Boost.Asio + Boost.Beast)
- **OpenCV** — image decode, resize, encode (cv::imdecode, cv::resize, cv::imencode)
- **nlohmann/json** — JSON parsing and serialization
- **Docker** — build and runtime environment

## API

### POST /resize_image

**Request:**
```json
{
  "input_jpeg": "<base64-encoded JPEG>",
  "desired_width": 320,
  "desired_height": 240
}
```

**Success Response (HTTP 200):**
```json
{
  "code": 200,
  "message": "success",
  "output_jpeg": "<base64-encoded resized JPEG>"
}
```

**Error Response (HTTP 400/500):**
```json
{
  "code": 400,
  "message": "<error description>"
}
```

## Build and Run

### Requirements
- Docker Desktop installed and running

### 1. Clone the repo
```bash
git clone https://github.com/haykalalvi/nodeflux-image-resize.git
cd nodeflux-image-resize
```

### 2. Build the Docker image
```bash
docker build -t image-resize-server .
```
> First build takes ~10 minutes (compiles Boost 1.83 from source).
> Subsequent builds use Docker cache and take ~30 seconds.

### 3. Run the server
```bash
docker run --rm -p 8080:8080 image-resize-server
```
Server listens on `http://0.0.0.0:8080`.

## Testing

### Quick test with curl

```bash
# Create a test image and encode it
python3 -c "
import numpy as np, cv2
img = np.zeros((480,640,3), dtype='uint8')
img[:] = (100,150,200)
cv2.imwrite('test.jpg', img)
"
B64=$(base64 -i test.jpg | tr -d '\n')

# Send request
curl -s -X POST http://localhost:8080/resize_image \
  -H "Content-Type: application/json" \
  -d "{\"input_jpeg\": \"$B64\", \"desired_width\": 320, \"desired_height\": 240}" \
  | python3 -m json.tool
```

### Error handling tests

```bash
# Missing fields → 400
curl -s -X POST http://localhost:8080/resize_image \
  -H "Content-Type: application/json" \
  -d '{"input_jpeg": "abc123"}' | python3 -m json.tool

# Invalid dimensions → 400
curl -s -X POST http://localhost:8080/resize_image \
  -H "Content-Type: application/json" \
  -d '{"input_jpeg": "abc", "desired_width": -1, "desired_height": 240}' \
  | python3 -m json.tool

# Malformed JSON → 400
curl -s -X POST http://localhost:8080/resize_image \
  -H "Content-Type: application/json" \
  -d 'this is not json' | python3 -m json.tool
```
