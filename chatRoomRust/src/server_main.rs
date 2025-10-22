use std::env;

mod message;
mod chatroom;
mod client;
mod server;

#[tokio::main]
async fn main() -> std::io::Result<()> {
    let args: Vec<String> = env::args().collect();
    if args.len() < 2 {
        eprintln!("Usage: {} <port>", args[0]);
        return Err(std::io::Error::new(std::io::ErrorKind::InvalidInput, "Missing port"));
    }
    server::run_server(&args[1]).await
}