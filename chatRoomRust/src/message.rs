// Import str module for string operations
use std::str;
// Import io module for input/output error handling
use std::io;

// Derive the Clone trait to allow Message instances to be cloned
#[derive(Clone)]
// Define the Message struct to represent a chat message
pub struct Message {
    // Fixed-size array to store the message header and body
    data: [u8; Self::HEADER + Self::MAX_BYTES],
    // Length of the message body in bytes
    body_length: usize,
}

// Implementation block for Message
impl Message {
    // Constant for the maximum body size in bytes (512 bytes)
    pub const MAX_BYTES: usize = 512;
    // Constant for the header size in bytes (4 bytes)
    pub const HEADER: usize = 4;

    // Constructor to create a new Message instance
    pub fn new() -> Self {
        Message {
            // Initialize the data array with zeros
            data: [0; Self::HEADER + Self::MAX_BYTES],
            // Initialize body length to 0
            body_length: 0,
        }
    }

    // Method to create a Message from a string
    pub fn from_string(message: &str) -> Self {
        // Create a new Message instance
        let mut msg = Message::new();
        // Set the body length, capped at MAX_BYTES
        msg.body_length = msg.get_new_body_length(message.len());
        // Encode the header with the body length
        msg.encode_header();
        // Copy the message bytes into the data array after the header
        msg.data[Self::HEADER..Self::HEADER + msg.body_length]
            .copy_from_slice(&message.as_bytes()[..msg.body_length]);
        // Return the constructed Message
        msg
    }

    // Method to print the message body
    pub fn print_message(&self) {
        // Get the message body as a String
        let message = self.get_body();
        // Print the message with a prefix
        println!("Message received: {}", message);
    }

    // Method to get a slice of the data array (header + body)
    pub fn get_data(&self) -> &[u8] {
        // Return a slice including the header and body
        &self.data[..Self::HEADER + self.body_length]
    }

    // Method to extract the message body as a String
    pub fn get_body(&self) -> String {
        // Get the full data slice (header + body)
        let data = self.get_data();
        // Extract the body portion after the header
        let body_slice = &data[Self::HEADER..Self::HEADER + self.body_length];
        // Convert the body slice to a String, handling invalid UTF-8
        String::from_utf8_lossy(body_slice).into_owned()
    }

    // Private method to calculate the new body length, capped at MAX_BYTES
    fn get_new_body_length(&self, new_length: usize) -> usize {
        // Return the minimum of the input length and MAX_BYTES
        new_length.min(Self::MAX_BYTES)
    }

    // Private method to encode the body length into the header
    fn encode_header(&mut self) {
        // Format the body length as a 4-digit string (e.g., "0032")
        let header_str = format!("{:04}", self.body_length);
        // Copy the header string bytes into the first 4 bytes of the data array
        self.data[..Self::HEADER].copy_from_slice(header_str.as_bytes());
    }

    // Method to decode the header and set the body length
    pub fn decode_header(&mut self) -> io::Result<()> {
        // Get the header slice (first 4 bytes)
        let header_slice = &self.data[..Self::HEADER];
        // Convert the header slice to a UTF-8 string
        let header_str = str::from_utf8(header_slice)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidData, e))?;
        // Parse the header string to a usize
        let header_value: usize = header_str
            .trim()
            .parse()
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidData, e))?;
        // Check if the header value exceeds MAX_BYTES
        if header_value > Self::MAX_BYTES {
            // Set body length to 0 to indicate an error
            self.body_length = 0;
            // Return an error for exceeding maximum body length
            return Err(io::Error::new(
                io::ErrorKind::InvalidData,
                "Body length exceeds maximum",
            ));
        }
        // Set the body length from the parsed header value
        self.body_length = header_value;
        // Return Ok to indicate successful decoding
        Ok(())
    }

    // Method to get the current body length
    pub fn get_body_length(&self) -> usize {
        // Return the stored body length
        self.body_length
    }
}