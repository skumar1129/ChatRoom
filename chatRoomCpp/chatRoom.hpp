// Header file defining the core components of a chat room server.
// Includes Participant, Room, and Session classes for managing client connections
// and message delivery using Boost.Asio for asynchronous network communication.

#include <iostream>                      // For standard input/output operations (e.g., std::cout, std::cerr).

#ifndef CHATROOM_HPP                    // Include guard to prevent multiple inclusions of this header.
#define CHATROOM_HPP

#include "message.hpp"                   // Include the Message class for encoding/decoding messages.
#include <deque>                        // For std::deque to store messages in a queue.
#include <set>                          // For std::set to store unique participant pointers.
#include <memory>                       // For std::shared_ptr and std::enable_shared_from_this.
#include <sys/socket.h>                 // For POSIX socket APIs (though not directly used here).
#include <unistd.h>                     // For POSIX functions like close() (though not directly used here).
#include <iostream>                     // Repeated inclusion (redundant, as it's already included above).
#include <boost/asio.hpp>               // Include Boost.Asio for asynchronous network I/O.

using boost::asio::ip::tcp;             // Alias for Boost.Asio's TCP namespace to simplify code.

// Abstract base class defining the interface for chat room participants.
// Participants can receive and send messages.
class Participant {
public:
    // Pure virtual function to deliver a message to the participant.
    // @param message The message to be delivered.
    virtual void deliver(Message& message) = 0;

    // Pure virtual function to write a message to the participant's socket.
    // @param message The message to be written.
    virtual void write(Message &message) = 0;

    // Virtual destructor to ensure proper cleanup in derived classes.
    virtual ~Participant() = default;
};

// Type alias for a shared pointer to a Participant, used for managing participant lifetimes.
typedef std::shared_ptr<Participant> ParticipantPointer;

// Room class to manage chat room participants and message broadcasting.
class Room {
public:
    // Adds a participant to the chat room.
    // @param participant Shared pointer to the participant to be added.
    void join(ParticipantPointer participant);

    // Removes a participant from the chat room.
    // @param participant Shared pointer to the participant to be removed.
    void leave(ParticipantPointer participant);

    // Delivers a message to all participants except the sender.
    // @param participantPointer The sender of the message (excluded from delivery).
    // @param message The message to be delivered.
    void deliver(ParticipantPointer participantPointer, Message &message);

private:
    // Queue to store messages (though not used in this header; likely used in implementation).
    std::deque<Message> messageQueue;

    // Constant defining the maximum number of participants allowed in the room.
    enum { maxParticipants = 100 };

    // Set of unique participant pointers to track active participants.
    std::set<ParticipantPointer> participants;
};

// Session class representing a single client connection to the chat room.
// Inherits from Participant for message delivery and enable_shared_from_this for safe shared pointer management.
class Session : public Participant, public std::enable_shared_from_this<Session> {
public:
    // Constructor to initialize a session with a socket and a reference to the chat room.
    // @param s The TCP socket for the client connection.
    // @param room Reference to the Room object managing participants.
    Session(tcp::socket s, Room &room);

    // Starts the session by initiating asynchronous read operations.
    void start();

    // Implements Participant's deliver method to queue a message for delivery.
    // @param message The message to be delivered to this session.
    void deliver(Message& message);

    // Implements Participant's write method to send a message to the client.
    // @param message The message to be written to the client's socket.
    void write(Message &message);

    // Initiates an asynchronous read operation to receive messages from the client.
    void async_read();

    // Initiates an asynchronous write operation to send a message to the client.
    // @param messageBody The body of the message to send.
    // @param messageLength The length of the message body.
    void async_write(std::string messageBody, size_t messageLength);

private:
    // The TCP socket for this client's connection.
    tcp::socket clientSocket;

    // Buffer for asynchronous read operations to store incoming data.
    boost::asio::streambuf buffer;

    // Reference to the Room object managing this session and other participants.
    Room& room;

    // Queue to store messages pending delivery to this client.
    std::deque<Message> messageQueue;
};

#endif CHATROOM_HPP              // End of include guard.