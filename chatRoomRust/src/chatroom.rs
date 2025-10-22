// Import the Message struct from the message module in the crate
use crate::message::Message;
// Import Arc (Atomic Reference Counting) for thread-safe reference counting
use std::sync::Arc;
// Import TcpStream for TCP connections, and Mutex for async locking
use tokio::net::TcpStream;
use tokio::sync::Mutex;
// Import AsyncReadExt and AsyncWriteExt for async read/write operations on streams
use tokio::io::{AsyncReadExt, AsyncWriteExt};
// Import BytesMut for mutable byte buffers and Buf for buffer operations
use bytes::{BytesMut, Buf};
// Import VecDeque for a double-ended queue to store messages
use std::collections::VecDeque;

// Define an async trait Participant with Send and Sync bounds for thread safety
#[async_trait::async_trait]
pub trait Participant: Send + Sync {
    // Define an async method deliver to send a message to a participant
    async fn deliver(&self, message: Message);
    // Define an async method write to write a message to a participant's stream
    async fn write(&self, message: Message);
}

// Define a type alias for a thread-safe, reference-counted pointer to a Participant trait object
pub type ParticipantPointer = Arc<dyn Participant>;

// Define the Room struct to manage the chat room state
pub struct Room {
    // A thread-safe queue for storing messages to be broadcast
    message_queue: Mutex<VecDeque<Message>>,
    // A thread-safe vector of participants in the room
    participants: Mutex<Vec<ParticipantPointer>>,
}

// Implementation block for Room
impl Room {
    // Constructor to create a new Room instance
    pub fn new() -> Self {
        Room {
            // Initialize an empty message queue wrapped in a Mutex for async access
            message_queue: Mutex::new(VecDeque::new()),
            // Initialize an empty vector of participants wrapped in a Mutex
            participants: Mutex::new(Vec::new()),
        }
    }

    // Async method to add a participant to the room
    pub async fn join(&self, participant: ParticipantPointer) {
        // Lock the participants vector and push the new participant
        self.participants.lock().await.push(participant);
    }

    // Async method to remove a participant from the room
    pub async fn leave(&self, participant: ParticipantPointer) {
        // Lock the participants vector
        let mut participants = self.participants.lock().await;
        // Remove participants that match the given participant (using pointer equality)
        participants.retain(|p| !Arc::ptr_eq(p, &participant));
    }

    // Async method to broadcast a message to all participants except the sender
    pub async fn deliver(&self, sender: ParticipantPointer, message: Message) {
        // Lock the message queue
        let mut queue = self.message_queue.lock().await;
        // Add the message to the back of the queue
        queue.push_back(message);
        // Process all messages in the queue
        while let Some(msg) = queue.pop_front() {
            // Lock the participants vector
            let participants = self.participants.lock().await;
            // Iterate over all participants
            for participant in participants.iter() {
                // Skip the sender to avoid echoing the message back
                if !Arc::ptr_eq(participant, &sender) {
                    // Deliver a cloned copy of the message to the participant
                    participant.deliver(msg.clone()).await;
                }
            }
        }
    }
}

// Define the Session struct to represent a single client connection
pub struct Session {
    // A thread-safe TCP stream for communication
    stream: Mutex<TcpStream>,
    // A shared reference to the Room this session belongs to
    room: Arc<Room>,
    // A thread-safe queue for outgoing messages for this session
    message_queue: Mutex<VecDeque<Message>>,
}

// Implementation block for Session
impl Session {
    // Constructor to create a new Session instance
    pub fn new(stream: TcpStream, room: Arc<Room>) -> Self {
        Session {
            // Wrap the TCP stream in a Mutex for async access
            stream: Mutex::new(stream),
            // Store the shared Room reference
            room,
            // Initialize an empty message queue for this session
            message_queue: Mutex::new(VecDeque::new()),
        }
    }

    // Async method to start the session
    pub async fn start(self: Arc<Self>) {
        // Add this session to the room as a participant
        self.room.join(self.clone()).await;
        // Start reading from the TCP stream
        self.async_read().await;
    }

    // Async method to read incoming messages from the TCP stream
    async fn async_read(self: Arc<Self>) {
        // Create a mutable byte buffer with 1024 bytes capacity
        let mut buffer = BytesMut::with_capacity(1024);
        // Continuously read from the stream
        loop {
            // Lock the TCP stream for exclusive access
            let mut stream = self.stream.lock().await;
            // Read data into the buffer asynchronously
            match stream.read_buf(&mut buffer).await {
                // If 0 bytes are read, the connection is closed
                Ok(0) => {
                    println!("Connection closed by peer");
                    // Remove this session from the room
                    self.room.leave(self.clone()).await;
                    break;
                }
                // If bytes are read successfully
                Ok(_n) => {
                    // Look for a newline character to delimit messages
                    if let Some(pos) = buffer.iter().position(|&b| b == b'\n') {
                        // Convert the buffer up to the newline into a String
                        let data = String::from_utf8_lossy(&buffer[..pos]).into_owned();
                        // Advance the buffer past the newline
                        buffer.advance(pos + 1);
                        // Print the received message
                        println!("Received: {}", data);
                        // Create a Message from the received data
                        let message = Message::from_string(&data);
                        // Broadcast the message to other participants
                        self.room.deliver(self.clone(), message).await;
                    }
                }
                // If an error occurs while reading
                Err(e) => {
                    println!("Read error: {}", e);
                    // Remove this session from the room
                    self.room.leave(self.clone()).await;
                    break;
                }
            }
        }
    }

    // Async method to write a message to the TCP stream
    async fn async_write(&self, message_body: String, message_length: usize) {
        // Lock the TCP stream for exclusive access
        let mut stream = self.stream.lock().await;
        // Write the message body (up to message_length) to the stream
        if let Err(e) = stream.write_all(&message_body.as_bytes()[..message_length]).await {
            // Print any write errors
            eprintln!("Write error: {}", e);
        } else {
            // Confirm successful write
            println!("Data is written to the stream");
        }
        // Flush the stream to ensure data is sent
        let _ = stream.flush().await;
    }
}

// Implement the Participant trait for Session
#[async_trait::async_trait]
impl Participant for Session {
    // Async method to deliver a message to this session
    async fn deliver(&self, message: Message) {
        // Lock the session's message queue
        let mut queue = self.message_queue.lock().await;
        // Add the message to the queue
        queue.push_back(message);
        // Process all messages in the queue
        while let Some(msg) = queue.pop_front() {
            // Create a mutable copy of the message
            let mut temp_msg = msg;
            // Decode the message header
            if temp_msg.decode_header().is_ok() {
                // Get the message body as a String
                let body = temp_msg.get_body();
                // Write the message to the stream
                self.async_write(body, temp_msg.get_body_length()).await;
            } else {
                // Print an error if the message length is invalid
                println!("Message length exceeds the max length");
            }
        }
    }

    // Async method to write a message (delegates to deliver)
    async fn write(&self, message: Message) {
        // Call deliver to handle the message
        self.deliver(message).await;
    }
}