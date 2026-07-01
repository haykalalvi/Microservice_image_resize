

//The logic that act as the heart of program
//1. HTTP server setup
//2. Image processing (resizing logic)
//3. base64 encoding/decoding execution
//4. Error handling

// Call every external declaration this file depends
#include "libasyik/service.hpp"
#include "libasyik/http.hpp"
#include "nlohmann/json.hpp"
#include "opencv2/opencv.hpp"
#include "base64.hpp"

// Standard C++ headers
#include <string>
#include <vector>
#include <stdexcept>
#include <iostream>

// Create alias
using json = nlohmann::json;

// Image Processing Function 
// Takes base64-encoded input JPEG, resizes it, returns base64-encoded output
// Throws std::invalid_argument for bad input (caller handles HTTP error codes)
// RAII: cv::Mat manages its own memory — no manual new/delete needed.
std::string resize_image(
    const std::string& input_b64,
    int target_width,
    int target_height)
{
    // Validate dimensions(use throw as an excepcion mechanism, will be catch by the catch block)
    if (target_width <= 0 || target_height <= 0) {
        throw std::invalid_argument(
            "desired_width and desired_height must be positive integers");
    }

    // Decode base64 text string → raw JPEG bytes 
    std::vector<uchar> jpeg_bytes;
    try {
        jpeg_bytes = base64_decode(input_b64);
    } catch (const std::invalid_argument& e) { // Exception translation, catch the low-level error from the base64_decode function. good API design
        throw std::invalid_argument(
            std::string("Invalid base64 encoding: ") + e.what());
    }
    // Decoding produced zero bytes defensive check
    if (jpeg_bytes.empty()) {
        throw std::invalid_argument("Decoded image data is empty");
    }

    // Decode JPEG bytes → cv::Mat (in-memory, no file needed)
    // cv::imdecode reads encoded bytes from a memory buffer into a 3-channel BGR image
    // cv::Mat is equivalen to numpy array in python opencv
    cv::Mat input_img = cv::imdecode(jpeg_bytes, cv::IMREAD_COLOR);

    // Defensive check when the bytes couldn't be interpreted as a valid image
    if (input_img.empty()) {
        throw std::invalid_argument( // bad input problem, maps to HTTP 400  
            "Could not decode image — data may not be a valid JPEG");
    }

    // Resize
    // cv::INTER_LINEAR = bilinear interpolation (good quality/speed balance), estimates new pixel values by blending the nearest surrounding original pixels.
    // Equivalent to cv2.resize(..., interpolation=cv2.INTER_LINEAR) in Python
    cv::Mat output_img;
    cv::resize(input_img, output_img,
               cv::Size(target_width, target_height),
               0, 0, cv::INTER_LINEAR);

    // Encode output cv::Mat → JPEG bytes
    std::vector<uchar> output_bytes;
    bool success = cv::imencode(".jpg", output_img, output_bytes);
    // defensive check via its boolean return value
    if (!success) {
        throw std::runtime_error("Failed to encode output image as JPEG"); // server-side problem, maps to HTTP 500
    }

    // Encode output bytes → base64 string
    return base64_encode(output_bytes);
}


// Main | HTTP Server Setup 
int main() {
    std::cout << "[INFO] Starting image resize server on port 8080...\n";

    // asyik::make_service() creates the event loop (based on Boost.Asio)
    // Think of it as the "engine" that keeps the server running
    auto as = asyik::make_service();

    // make_http_server binds to all interfaces (0.0.0.0) on port 8080
    // "0.0.0.0" means "accept connections from any network interface"
    auto server = asyik::make_http_server(as, "0.0.0.0", 8080);

    // Register the single API endpoint
    // Act as "one button"
    // libasyik will call this lambda every time POST /resize_image arrives
    server->on_http_request("/resize_image", "POST",
        [](auto req, auto args)
        {
            // Parse JSON request body
            json response_json;

            try {
                // Parse the raw request body string as JSON
                json request_json = json::parse(req->body);

                // Validate required fields 
                // If any field is missing, .at() throws std::out_of_range
                if (!request_json.contains("input_jpeg") ||
                    !request_json.contains("desired_width") ||
                    !request_json.contains("desired_height")) {
                    throw std::invalid_argument(
                        "Missing required fields: input_jpeg, "
                        "desired_width, desired_height");
                }
                // Extract values with proper conversion (JSON number to C++ int)
                std::string input_b64 = request_json.at("input_jpeg");
                int width  = request_json.at("desired_width");
                int height = request_json.at("desired_height");

                // Call image processing 
                std::string output_b64 = resize_image(input_b64, width, height);

                // Build success response
                response_json["code"]        = 200; // field inside JSON payload
                response_json["message"]     = "success";
                response_json["output_jpeg"] = output_b64;

                req->response.result(200); // HTTP respons line

            // catch order from specific -> general
            } catch (const json::parse_error& e) {
                // JSON was malformed (not valid JSON at all)
                response_json["code"]    = 400;
                response_json["message"] = std::string("Invalid JSON: ") + e.what();
                req->response.result(400);

            } catch (const std::invalid_argument& e) {
                // Bad input: wrong fields, bad base64, invalid image, bad dimensions
                response_json["code"]    = 400;
                response_json["message"] = e.what();
                req->response.result(400);

            } catch (const std::exception& e) {
                // Catch-all for unexpected server-side errors
                response_json["code"]    = 500;
                response_json["message"] = std::string("Server error: ") + e.what();
                req->response.result(500);
            }

            // Set response headers and body 
            req->response.headers.set("content-type", "application/json");
            req->response.body = response_json.dump();
        }
    );

    std::cout << "[INFO] Server ready. Listening on http://0.0.0.0:8080\n";
    std::cout << "[INFO] Endpoint: POST /resize_image\n";

    // Start the event loop, this blocks and keeps the server running
    as->run();

    return 0;
}