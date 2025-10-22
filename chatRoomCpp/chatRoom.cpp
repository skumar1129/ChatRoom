// server.cpp
// Implementation of the server-side functionality for a chat room application.
// Defines the Room and Session class methods, and sets up a TCP server using Boost.Asio
// to accept client connections, manage sessions, and broadcast messages.

#include "chatRoom.hpp"                    // Include the chat room header defining Participant, Room, and Session classes.

/*
when client joins, it should join a room.
hence a session(socket, room) will be created and this client will have a session
now, whenever it wants to start its delivery it call call start() function, where it will listen for incoming messages and push to the message Queue of the room
when client wants to send message it can call session's deliver() message
session will call deliver() to deliver the message to the room
room will call write() function to write any message to the client's queue
It will trigger the write() for each participant except the sender itself
*/

// Adds a participant to the Room's set of participants.
// @param participant Shared pointer to the participant (Session) to add.
void Room::join(ParticipantPointer participant) {
    this->participants.insert(participant); // Insert the participant into the set of participants.
}

// Removes a participant from the Room's set of participants.
// @param participant Shared pointer to the participant (Session) to remove.
void Room::leave(ParticipantPointer participant) {
    this->participants.erase(participant); // Remove the participant from the set.
}

// Delivers a message to all participants in the Room except the sender.
// @param participant The sender of the message (excluded from delivery).
// @param message The Message object to broadcast.
void Room::deliver(ParticipantPointer participant, Message &message) {
    messageQueue.push_back(message);       // Add the message to the Room's message queue.
    while (!messageQueue.empty()) {        // Process all messages in the queue.
        Message msg = messageQueue.front(); // Get the front message from the queue.
        messageQueue.pop_front();           // Remove the front message from the queue.
        
        // Iterate over all participants in the Room.
        for (ParticipantPointer _participant : participants) {
            if (participant != _participant) { // Skip the sender to avoid echoing the message back.
                _participant->write(msg);     // Call write() on each participant to send the message.
            }
        }
    }
}

// Initiates an asynchronous read operation to receive messages from the client.
void Session::async_read() {
    auto self(shared_from_this()); // Create a shared pointer to this Session to ensure lifetime during async operations.
    // Start an asynchronous read until a newline (\n) is received.
    boost::asio::async_read_until(clientSocket, buffer, "\n",
        // Lambda callback executed when the read completes or an error occurs.
        // @param ec Error code indicating success or failure.
        // @param bytes_transferred Number of bytes read.
        [this, self](boost::system::error_code ec, std::size_t bytes_transferred) {
            if (!ec) { // Check if the read operation was successful (no error).
                // Extract the received data from the buffer into a string.
                std::string data(boost::asio::buffers_begin(buffer.data()), 
                                 boost::asio::buffers_begin(buffer.data()) + bytes_transferred);
                buffer.consume(bytes_transferred); // Remove the processed data from the buffer.
                std::cout << "Received: " << data << std::endl; // Print the received message for debugging.
                
                Message message(data);         // Create a Message object from the received data.
                deliver(message);             // Deliver the message to the Room for broadcasting.
                async_read();                 // Recursively call async_read to continue receiving messages.
            } else { // Handle errors (e.g., disconnection or read failure).
                room.leave(shared_from_this()); // Remove this Session from the Room.
                if (ec == boost::asio::error::eof) { // Check for end-of-file (client disconnected).
                    std::cout << "Connection closed by peer" << std::endl;
                } else { // Other read errors.
                    std::cout << "Read error: " << ec.message() << std::endl;
                }
            }
        }
    );
}

// Initiates an asynchronous write operation to send a message to the client.
// @param messageBody The body of the message to send.
// @param messageLength The length of the message body.
void Session::async_write(std::string messageBody, size_t messageLength) {
    // Define a lambda callback for handling write completion or errors.
    auto write_handler = [&](boost::system::error_code ec, std::size_t /*bytes_transferred*/) {
        if (!ec) { // Check if the write operation was successful.
            std::cout << "Data is written to the socket: " << std::endl; // Print success message.
        } else { // Handle write errors.
            std::cerr << "Write error: " << ec.message() << std::endl; // Print error message.
        }
    };
    // Start an asynchronous write operation to send the message body.
    boost::asio::async_write(clientSocket, boost::asio::buffer(messageBody, messageLength), write_handler);
}

// Starts the Session by joining the Room and initiating asynchronous reads.
void Session::start() {
    room.join(shared_from_this()); // Add this Session to the Room as a participant.
    async_read();                  // Begin asynchronous reading to receive client messages.
}

// Constructor for Session, initializing the socket and Room reference.
// @param s The TCP socket for the client connection (moved to avoid copying).
// @param r Reference to the Room managing participants.
Session::Session(tcp::socket s, Room& r) : clientSocket(std::move(s)), room(r) {}

// Writes a message to the client's socket, queuing it if necessary.
// @param message The Message object to send.
void Session::write(Message &message) {
    messageQueue.push_back(message);   // Add the message to the Session's message queue.
    while (messageQueue.size() != 0) { // Process all messages in the queue.
        Message message = messageQueue.front(); // Get the front message from the queue.
        messageQueue.pop_front();               // Remove the front message from the queue.
        bool header_decode = message.decodeHeader(); // Decode the message header to get the body length.
        if (header_decode) {                    // Check if the header was decoded successfully.
            std::string body = message.getBody(); // Extract the message body as a string.
            async_write(body, message.getBodyLength()); // Send the body asynchronously.
        } else { // Handle invalid header (e.g., body length exceeds max).
            std::cout << "Message length exceeds the max length" << std::endl; // Print error message.
        }
    }
}

// Delivers a message to the Room for broadcasting to other participants.
// @param incomingMessage The Message object to deliver.
void Session::deliver(Message& incomingMessage) {
    room.deliver(shared_from_this(), incomingMessage); // Forward the message to the Room.
}

// Function to asynchronously accept new client connections.
// @param io The Boost.Asio I/O context for managing asynchronous operations.
// @param port The port number as a string (not used in this function).
// @param acceptor The TCP acceptor for listening for connections.
// @param room The Room object managing participants.
// @param endpoint The TCP endpoint specifying the server's address and port.
void accept_connection(boost::asio::io_context &io, char *port, tcp::acceptor &acceptor, Room &room, const tcp::endpoint& endpoint) {
    tcp::socket socket(io); // Create a new socket for the incoming connection.
    // Start an asynchronous accept operation.
    acceptor.async_accept([&](boost::system::error_code ec, tcp::socket socket) {
        if (!ec) { // Check if the accept operation was successful.
            // Create a new Session for the client and start it.
            std::shared_ptr<Session> session = std::make_shared<Session>(std::move(socket), room);
            session->start(); // Start the session (join Room and begin reading).
        }
        // Recursively call accept_connection to continue accepting new clients.
        accept_connection(io, port, acceptor, room, endpoint);
    });
}

// Main function to start the chat room server.
int main(int argc, char *argv[]) {
    try {
        // Check if the port number is provided as a command-line argument.
        if (argc < 2) {
            std::cerr << "Usage: server <port> [<port> ...]\n"; // Print usage error.
            return 1;                                        // Exit with error code.
        }
        Room room;                                         // Create a Room object to manage participants.
        boost::asio::io_context io_context;                // Create an I/O context for Boost.Asio operations.
        // Create a TCP endpoint for IPv4 using the provided port.
        tcp::endpoint endpoint(tcp::v4(), atoi(argv[1]));
        // Create a TCP acceptor to listen for connections on the specified port.
        tcp::acceptor acceptor(io_context, tcp::endpoint(tcp::v4(), std::atoi(argv[1])));
        // Start accepting client connections.
        accept_connection(io_context, argv[1], acceptor, room, endpoint);
        io_context.run();                                   // Run the I/O context to process asynchronous operations.
    }
    catch (std::exception& e) {                            // Catch any exceptions thrown during execution.
        std::cerr << "Exception: " << e.what() << "\n";    // Print the exception message.
    }
    return 0;                                              // Exit successfully.
}