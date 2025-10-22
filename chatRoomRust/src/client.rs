// Import TcpStream for establishing TCP connections
use tokio::net::TcpStream;
// Import AsyncReadExt and AsyncWriteExt for asynchronous read/write operations
use tokio::io::{AsyncReadExt, AsyncWriteExt};
// Import BytesMut for mutable byte buffers and Buf for buffer operations
use bytes::{BytesMut, Buf};
// Import io and Write for standard input/output operations
use std::io::{self, Write};
// Import select! macro for handling multiple async operations concurrently
use tokio::select;

// Define an async function to run the client, taking a port number as a string
pub async fn run_client(port: &str) -> io::Result<()> {
    // Connect to the server at 127.0.0.1 on the specified port
    let stream = TcpStream::connect(format!("127.0.0.1:{}", port)).await?;
    // Print confirmation of successful connection
    println!("Connected to server");

    // Split the TCP stream into read and write halves for concurrent access
    let (mut read_half, mut write_half) = stream.into_split();

    // Spawn an async task to handle reading from the server
    let mut read_handle = tokio::spawn(async move {
        // Create a mutable byte buffer with 1024 bytes capacity
        let mut buffer = BytesMut::with_capacity(1024);
        // Continuously read from the server
        loop {
            // Read data into the buffer asynchronously
            match read_half.read_buf(&mut buffer).await {
                // If 0 bytes are read, the server has disconnected
                Ok(0) => {
                    println!("Server disconnected");
                    break;
                }
                // If bytes are read successfully
                Ok(_n) => {
                    // Look for a newline character to delimit messages
                    if let Some(pos) = buffer.iter().position(|&b| b == b'\n') {
                        // Convert the buffer up to the newline into a String
                        let received = String::from_utf8_lossy(&buffer[..pos]).into_owned();
                        // Advance the buffer past the newline
                        buffer.advance(pos + 1);
                        // Print the received message from the server
                        println!("Server: {}", received);
                    }
                }
                // If an error occurs while reading
                Err(e) => {
                    println!("Read error: {}", e);
                    break;
                }
            }
        }
        // Return Ok(()) to indicate successful task completion
        Ok::<(), io::Error>(())
    });

    // Create a String to store user input
    let mut input = String::new();
    // Start a loop to handle user input and server messages concurrently
    loop {
        // Use select! to handle multiple async operations
        select! {
            // Async block to read user input from stdin
            result = async {
                // Print a prompt for the user to enter a message
                print!("Enter message: ");
                // Flush stdout to ensure the prompt is displayed
                io::stdout().flush()?;
                // Clear the input buffer for new input
                input.clear();
                // Read a line from stdin into the input buffer
                io::stdin().read_line(&mut input)?;
                // Return the trimmed input as a String
                Ok::<_, io::Error>(input.trim().to_string())
            } => {
                // Get the result of the input operation
                let data = result?;
                // Check if the user entered "exit" to terminate the client
                if data == "exit" {
                    break;
                }
                // Format the input with a newline for sending
                let data = format!("{}\n", data);
                // Write the input to the server asynchronously
                write_half.write_all(data.as_bytes()).await?;
            }
            // Branch to handle completion of the read task
            result = &mut read_handle => {
                // Await the read task and propagate any errors
                result??;
                // Break the loop if the read task completes (server disconnected)
                break;
            }
        }
    }

    // Ensure the read task is awaited if not already completed
    let _ = read_handle.await;

    // Return Ok(()) to indicate successful client execution
    Ok(())
}