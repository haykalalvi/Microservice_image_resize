//Describes the logic of base64 encoding/decoding system


#pragma once
#include <string>
#include <vector>
#include <stdexcept>

/*
 * Base64 encoding/decoding
 * Used to convert binary JPEG bytes ↔ text strings for JSON transport
 */

static const std::string BASE64_CHARS =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "abcdefghijklmnopqrstuvwxyz"
    "0123456789+/";

// Encode raw bytes → base64 string
std::string base64_encode(const std::vector<uchar>& data) {
    std::string result;
    int i = 0;
    unsigned char char3[3], char4[4];
    size_t len = data.size();
    size_t pos = 0;

    while (len--) {
        char3[i++] = data[pos++];
        if (i == 3) {
            char4[0] = (char3[0] & 0xfc) >> 2;
            char4[1] = ((char3[0] & 0x03) << 4) + ((char3[1] & 0xf0) >> 4);
            char4[2] = ((char3[1] & 0x0f) << 2) + ((char3[2] & 0xc0) >> 6);
            char4[3] = char3[2] & 0x3f;
            for (i = 0; i < 4; i++) result += BASE64_CHARS[char4[i]];
            i = 0;
        }
    }

    if (i) { // when there is some inclomplete full 3 byte group
        for (int j = i; j < 3; j++) char3[j] = '\0';
        char4[0] = (char3[0] & 0xfc) >> 2;
        char4[1] = ((char3[0] & 0x03) << 4) + ((char3[1] & 0xf0) >> 4);
        char4[2] = ((char3[1] & 0x0f) << 2) + ((char3[2] & 0xc0) >> 6);
        char4[3] = char3[2] & 0x3f;
        for (int j = 0; j < i + 1; j++) result += BASE64_CHARS[char4[j]];
        while (i++ < 3) result += '=';
    }

    return result;
}

// Decode base64 string → raw bytes
std::vector<uchar> base64_decode(const std::string& encoded) {
    size_t len = encoded.size();
    int i = 0;
    unsigned char char3[3], char4[4];
    std::vector<uchar> result;

    for (size_t pos = 0; pos < len; pos++) {
        char c = encoded[pos];
        if (c == '=') break;  // padding = end of data

        size_t idx = BASE64_CHARS.find(c);
        if (idx == std::string::npos)
            throw std::invalid_argument("Invalid base64 character");

        char4[i++] = static_cast<unsigned char>(idx);
        if (i == 4) {
            char3[0] = (char4[0] << 2) + ((char4[1] & 0x30) >> 4);
            char3[1] = ((char4[1] & 0xf) << 4) + ((char4[2] & 0x3c) >> 2);
            char3[2] = ((char4[2] & 0x3) << 6) + char4[3];
            for (i = 0; i < 3; i++) result.push_back(char3[i]);
            i = 0;
        }
    }

    if (i) {
        for (int j = i; j < 4; j++) char4[j] = 0;
        char3[0] = (char4[0] << 2) + ((char4[1] & 0x30) >> 4);
        char3[1] = ((char4[1] & 0xf) << 4) + ((char4[2] & 0x3c) >> 2);
        char3[2] = ((char4[2] & 0x3) << 6) + char4[3];
        for (int j = 0; j < i - 1; j++) result.push_back(char3[j]);
    }

    return result;
}