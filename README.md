# Chat Room Application (C++ and Rust)

## Project Overview

This project provides a simple chat room application implemented in both C++ (`chatRoomCpp`) and Rust (`chatRoomRust`). The C++ version uses `Boost.Asio` for asynchronous network communication, while the Rust version uses the `tokio` crate for equivalent functionality. Both implementations allow multiple clients to connect to a server, join a chat room, and exchange messages in real-time. The application supports asynchronous I/O and concurrent client handling, with a focus on robust message encoding and delivery.

## Key Features

- **Asynchronous Communication**:
  - **C++**: Uses `Boost.Asio` for non-blocking I/O to handle multiple clients concurrently.
  - **Rust**: Uses `tokio` for asynchronous I/O with `async`/`await` for clean, non-blocking operations.
- **Concurrent Client Handling**:
  - **C++**: Employs threading (via `std::thread` or Boost.Asio’s `io_context`) to manage client sessions.
  - **Rust**: Uses `tokio`’s task spawning for lightweight, asynchronous concurrency.
- **Room Management**: Provides a `Room` abstraction to manage connected clients and broadcast messages.
- **Message Handling**: Uses a `Message` class/struct with a 4-byte header encoding the body length (up to 512 bytes) for reliable message transmission.

## Architecture

The project consists of the following key components, implemented in both C++ and Rust:

- **`Message` (C++: `Message` class, Rust: `Message` struct)**:
  - Represents a chat message with a 4-byte header (encoding body length) and a body (up to 512 bytes).
  - Handles encoding/decoding of messages for network transmission.
  - Provides methods to access the message body, full data, and body length.
- **`Participant` (C++: Abstract class, Rust: Trait)**:
  - Defines an interface for entities (clients) that can send and receive messages.
  - Includes methods for delivering and writing messages.
- **`Session` (C++: `Session` class, Rust: `Session` struct)**:
  - Represents a single client connection, handling asynchronous reading and writing of messages.
  - Manages a message queue for outgoing messages and interacts with the `Room` for broadcasting.
- **`Room` (C++: `Room` class, Rust: `Room` struct)**:
  - Manages a set of connected clients (participants) and broadcasts messages to all except the sender.
  - Tracks participants using a set (`std::set` in C++, `HashSet` in Rust) and maintains a message queue.
- **Server**:
  - **C++**: Uses Boost.Asio’s `io_context` and `tcp::acceptor` to accept client connections and create `Session` objects.
  - **Rust**: Uses `tokio::net::TcpListener` to accept connections and spawn `Session` tasks.
- **Client**:
  - **C++**: Uses `Boost.Asio` for asynchronous reading and a separate thread for user input.
  - **Rust**: Uses `tokio` for asynchronous reading and writing, with a task for reading and a main loop for input.

## Critical Functionalities

### Asynchronous I/O
- **C++**: Leverages Boost.Asio’s `async_read_until` and `async_write` for non-blocking I/O, with completion handlers capturing `shared_from_this()` for lifetime management.
- **Rust**: Uses `tokio`’s `AsyncReadExt` and `AsyncWriteExt` with `async`/`await`, managing lifetimes with `Arc` and `Weak` references.

### Concurrency
- **C++**: Uses threads (via `std::thread` or Boost.Asio’s `io_context`) to handle client sessions and user input concurrently.
- **Rust**: Uses `tokio`’s task system to spawn lightweight tasks for each client session and message handling, avoiding explicit threads.

### Session Management
- The `Session` class/struct manages a client’s connection, reading incoming messages (newline-delimited), encoding them into `Message` objects, and delivering them to the `Room`. It also writes messages to the client’s socket/stream.

### Room Management
- The `Room` class/struct tracks all connected clients and broadcasts messages to all participants except the sender. It uses a message queue to buffer messages (though primarily processes them immediately).

### Message Encoding
- The `Message` class/struct encodes messages with a 4-byte header (storing the body length as a string) and a body up to 512 bytes, ensuring reliable transmission and parsing.

## Low-Level Design (LLD)

```mermaid
classDiagram
    class Participant {
        <<interface>> / <<trait>>
        +deliver(Message message)*
        +write(Message message)*
    }
    
    class Session {
        -TcpStream clientSocket (Rust)
        -tcp::socket clientSocket (C++)
        -BytesMut/streambuf buffer
        -Room room (reference)
        -VecDeque/deque~Message~ messageQueue
        +new()/Session(TcpStream/tcp::socket s, Room& room)
        +start()
        +deliver(Message message)
        +write(Message message)
        +async_read()
        +async_write(String/std::string messageBody, usize/size_t messageLength)
    }
    
    class Room {
        -VecDeque/deque~Message~ messageQueue
        -HashSet/Set~ParticipantPointer~ participants
        +new()/Room()
        +join(ParticipantPointer participant)
        +leave(ParticipantPointer participant)
        +deliver(ParticipantPointer participant, Message message)
    }
    
    class Message {
        -[u8]/char data[header+maxBytes]
        -usize/size_t bodyLength_
        +new()/Message()
        +from_string(std::string/str message)
        +get_data() &[u8]/std::string
        +get_body() String/std::string
        +get_new_body_length(usize/size_t newLength) usize/size_t
        +encode_header()
        +decode_header() Result<(),Error>/bool
        +get_body_length() usize/size_t
        +print_message()
    }
    
    class Server {
        -io_context (C++)
        -TcpListener/acceptor acceptor
        -Room room
        +main(int argc, char* argv[]) (C++)
        +run_server(str/String port) (Rust)
        +accept_connection(io_context, port, acceptor, room, endpoint) (C++)
    }
    
    class Client {
        -io_context (C++)
        -TcpStream/tcp::socket socket
        -task/thread input_task/thread
        +main(int argc, char* argv[]) (C++)
        +run_client(str/String port) (Rust)
        +async_read(TcpStream/tcp::socket& socket)
    }
    
    class AsyncIO {
        <<concept>>
        +C++: Boost.Asio io_context
        +Rust: Tokio runtime
        +async_read_until(delimiter)
        +async_write(buffer)
        +post/spawn(function)
    }
    
    class ConcurrencyModel {
        <<concept>>
        +C++: IO Thread (io_context.run())
        +Rust: Tokio Runtime
        +C++: Input Thread (std::thread)
        +Rust: Input Task (tokio::spawn)
        +Async Callbacks/Tasks
    }
    
    class MessageFlow {
        <<concept>>
        +Client Input → Socket/Stream Write
        +Socket/Stream Read → Message Parse → Room Broadcast
        +Room Broadcast → Session Queue → Socket/Stream Write
    }
    
    Participant <|-- Session
    Session *-- "1" Room : has-reference
    Session o-- "*" Message : manages-in-queue
    Room o-- "*" Message : manages-in-queue
    Room o-- "*" Participant : contains
    Server ..> Session : creates
    Server ..> Room : creates
    Client ..> Message : sends/receives
    Server ..> AsyncIO : uses
    Client ..> AsyncIO : uses
    Client -- ConcurrencyModel : implements
    Session -- AsyncIO : implements
    Message -- MessageFlow : participates-in
    
    note for MessageFlow "Message path:
    1. Client input → Client socket/stream
    2. Server reads from socket/stream
    3. Server creates Message
    4. Room broadcasts to participants
    5. Each Session queues message
    6. Session writes to client socket/stream"
    
    note for ConcurrencyModel "Concurrency architecture:
    1. C++: Main thread runs io_context
    2. Rust: Tokio runtime manages tasks
    3. Client has dedicated input thread/task
    4. All async operations handled by io_context/Tokio
    5. Socket/stream operations are non-blocking"
    
    note for AsyncIO "Asynchronous operations:
    1. C++: async_read_until()/async_write() with completion handlers
    2. Rust: AsyncReadExt/AsyncWriteExt with async/await
    3. Handlers capture shared_from_this() (C++) or Arc (Rust)
    4. post()/spawn() for thread-safe operations"
```
## How to Run
### C++
1. **Setup**:
   - Ensure `g++` and `make` are installed.
   - Ensure boost is installed, on MacOS run: `brew install boost`
2. **Build**:
   ```bash
   cd chatRoomCpp
   make
   ```
3. **Run**:
  - For server run: `./chatApp {port}`
  - For client run: `./clientApp {port}`

### Rust
1. **Setup**:
  - Ensure Cargo is installed  

2. **Build**:
  - For client run: `cargo build --release --bin chat_client`
  - For server run: `cargo build --release --bin chat_server`

3. **Run**:
  - For client run: `./target/release/chat_client {port}`
  - For server run: `./target/release/chat_server {port}`