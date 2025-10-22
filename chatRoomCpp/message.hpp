// Header file defining the Message class for a chat room application.
// This class encapsulates a message with a fixed-size header and body, handling encoding/decoding
// for network communication between clients and servers.

#ifndef MESSAGE_HPP
#define MESSAGE_HPP

#include <cstdlib>   // For atoi() and other standard C functions.
#include <cstring>   // For string manipulation functions like memcpy and strncpy.
#include <cstdio>    // For sprintf to format the header.
#include <string>    // For std::string to handle message content.
#include <iostream>  // For std::cout to print messages.

// Message class to represent a chat message with a fixed-size header and body.
// The header (4 bytes) stores the body length, and the body (up to 512 bytes) stores the message content.
// The class supports encoding/decoding for sending/receiving messages over a network.
class Message {
public:
    // Default constructor initializing an empty message with zero body length.
    Message() : bodyLength_(0) {}

    // Constants defining the maximum body size (512 bytes) and header size (4 bytes).
    enum { maxBytes = 512 };
    enum { header = 4 };

    // Parameterized constructor to create a message from a string.
    // The message is copied into the data buffer, and the header is encoded with the body length.
    // @param message The string content of the message.
    Message(std::string message) {
        bodyLength_ = getNewBodyLength(message.size()); // Set body length, capped at maxBytes.
        encodeHeader(); // Encode the body length into the header.
        std::memcpy(data + header, message.c_str(), bodyLength_); // Copy message into data buffer.
    }

    // Prints the message body to the console.
    // Retrieves the body using getBody() and outputs it with a prefix.
    void printMessage() {
        std::string message = getBody(); // Get the message body.
        std::cout << "Message received: " << message << std::endl;
    }

    // Retrieves the full message (header + body) as a string.
    // @return A string containing the header and body data.
    std::string getData() {
        int length = header + bodyLength_; // Total length of header and body.
        std::string result(data, length); // Create string from data buffer.
        return result;
    }

    // Retrieves only the message body as a string.
    // @return A string containing the body (excluding the header).
    std::string getBody() {
        std::string dataStr = getData(); // Get full data (header + body).
        std::string result = dataStr.substr(header, bodyLength_); // Extract body.
        return result;
    }

    // Determines the valid body length for a message, capping it at maxBytes.
    // @param newLength The desired body length.
    // @return The valid body length (min(newLength, maxBytes)).
    size_t getNewBodyLength(size_t newLength) {
        if (newLength > maxBytes) {
            return maxBytes; // Cap the length to prevent buffer overflow.
        }
        return newLength;
    }

    // Encodes the body length into the header (first 4 bytes of data).
    // The header is formatted as a 4-digit string representation of bodyLength_.
    void encodeHeader() {
        char new_header[header + 1] = ""; // Temporary buffer for header (null-terminated).
        sprintf(new_header, "%4d", static_cast<int>(bodyLength_)); // Format body length as 4-digit string.
        memcpy(data, new_header, header); // Copy header into data buffer.
    }

    // Decodes the header to extract the body length.
    // @return True if the header is valid and body length is within maxBytes, false otherwise.
    bool decodeHeader() {
        char new_header[header + 1] = ""; // Temporary buffer for header (null-terminated).
        strncpy(new_header, data, header); // Copy header from data buffer.
        new_header[header] = '\0'; // Null-terminate the header string.
        int headerValue = atoi(new_header); // Convert header to integer.
        if (headerValue > maxBytes) { // Check if body length exceeds maxBytes.
            bodyLength_ = 0; // Reset body length on invalid header.
            return false;
        }
        bodyLength_ = headerValue; // Set body length from header.
        return true;
    }

    // Retrieves the current body length.
    // @return The length of the message body.
    size_t getBodyLength() {
        return bodyLength_;
    }

private:
    char data[header + maxBytes]; // Buffer to store header (4 bytes) and body (up to 512 bytes).
    size_t bodyLength_; // Length of the message body (excluding header).
};

#endif // MESSAGE_HPP