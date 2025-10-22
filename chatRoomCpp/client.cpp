// Implementation of a Boost.Asio-based TCP client for a chat room application.
// This client connects to a server, sends messages asynchronously, and receives messages
// using asynchronous read operations. Messages are delimited by newlines.

#include "message.hpp"                     // Include the Message class header 
#include <iostream>                        // For standard input/output operations (e.g., std::cout, std::cin).
#include <boost/asio.hpp>                  // Include Boost.Asio for asynchronous network I/O.

using boost::asio::ip::tcp;                // Alias for Boost.Asio's TCP namespace to simplify code.

// Function to initiate an asynchronous read operation to receive messages from the server.
// @param socket The TCP socket connected to the server.
void async_read(tcp::socket &socket) {
    // Create a shared streambuf to store incoming data (shared_ptr ensures lifetime management).
    auto buffer = std::make_shared<boost::asio::streambuf>();
    // Start an asynchronous read operation until a newline (\n) is received.
    boost::asio::async_read_until(socket, *buffer, "\n",
        // Lambda callback executed when the read completes or an error occurs.
        // @param ec Error code indicating success or failure.
        // @param length Number of bytes read.
        [&socket, buffer](boost::system::error_code ec, std::size_t /*length*/) {
            if (!ec) {                     // Check if the read operation was successful (no error).
                std::istream is(buffer.get()); // Create an input stream from the buffer.
                std::string received;       // String to store the received message.
                std::getline(is, received); // Read a line from the buffer (up to the newline).
                std::cout << "Server: " << received << std::endl; // Print the received message.
                async_read(socket);         // Recursively call async_read to continue receiving messages.
            }
            // Note: Errors are not explicitly handled; the read stops on error (e.g., disconnection).
        }
    );
}

// Main function to run the client application.
int main(int argc, char* argv[]) {
    // Check if the port number is provided as a command-line argument.
    if (argc < 2) {
        std::cerr << "Provide port too as second argument" << std::endl; // Print usage error.
        return 1;                                                   // Exit with error code.
    }
    
    // Create an I/O context for Boost.Asio to manage asynchronous operations.
    boost::asio::io_context io_context;
    // Create a TCP socket associated with the I/O context.
    tcp::socket socket(io_context);
    // Create a resolver to resolve the server address and port.
    tcp::resolver resolver(io_context);

    // Resolve and connect to the server at 127.0.0.1 (localhost) using the provided port.
    boost::asio::connect(socket, resolver.resolve("127.0.0.1", argv[1]));

    // Start the asynchronous read operation to receive messages from the server.
    async_read(socket);

    // Create a thread to handle user input and message sending concurrently.
    std::thread t([&io_context, &socket]() {
        while (true) {                     // Infinite loop to continuously read user input.
            std::string data;              // String to store the user's input message.
            std::cout << "Enter message: "; // Prompt the user for input.
            std::getline(std::cin, data);  // Read a line of input from the user.
            data += "\n";                  // Append a newline as the message delimiter.

            // Post a write operation to the I/O context to send the message asynchronously.
            boost::asio::post(io_context, [&, data]() {
                // Write the message to the socket.
                boost::asio::write(socket, boost::asio::buffer(data));
            });
        }
    });

    // Run the I/O context to process all asynchronous operations (e.g., reads and writes).
    io_context.run();
    // Wait for the input thread to finish (though it runs indefinitely unless interrupted).
    t.join();

    // Exit the program successfully.
    return 0;
}