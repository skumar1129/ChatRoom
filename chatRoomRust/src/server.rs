// Import Room and Session structs from the chatroom module in the crate
use crate::chatroom::{Room, Session};
// Import TcpListener for listening to incoming TCP connections
use tokio::net::TcpListener;
// Import Arc for thread-safe reference counting
use std::sync::Arc;
// Import io for input/output error handling
use std::io;

// Define an async function to run the server, taking a port number as a string
pub async fn run_server(port: &str) -> io::Result<()> {
    // Create a new Room instance and wrap it in an Arc for sharing across tasks
    let room = Arc::new(Room::new());
    // Bind a TCP listener to the address 0.0.0.0 (all interfaces) on the specified port
    let listener = TcpListener::bind(format!("0.0.0.0:{}", port)).await?;
    // Print confirmation that the server is listening
    println!("Server listening on port {}", port);

    // Start an infinite loop to accept incoming connections
    loop {
        // Asynchronously accept a new TCP connection, getting the socket and client address
        let (socket, addr) = listener.accept().await?;
        // Print the address of the newly connected client
        println!("New connection: {}", addr);
        // Create a new Session for the client, wrapping it in an Arc for sharing
        let session = Arc::new(Session::new(socket, room.clone()));
        // Spawn a new async task to handle the session
        tokio::spawn({
            // Clone the session Arc for use in the async block
            let session = session.clone();
            // Define the async task to start the session
            async move {
                // Call the session's start method to handle client communication
                session.start().await;
            }
        });
    }
}