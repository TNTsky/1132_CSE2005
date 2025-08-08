# Assignment 1 : Client-Server Model and Threads

## Overview

This project implements an online chat application based on UNIX Socket and Pthread, supporting multi-user real-time communication and a synchronized whiteboard mechanism.


## Program Structure

### Server (server.cpp)

* **Connection Management**: Uses a 'map' to store online users'IP addresses and a 'set' to track all previously logged-in usernames to prevent duplicates.
* **Message Forwarding**: Receives and forwards messages; the 'schat' command allows users to occupy the whiteboard to demonstrate mutual exclusion.

### Client (client.cpp)
* **Command Validation**: Verifies command format before sending to reduce server-side processing.
* **Connection Management**: Connects to the server using a specified IP, port, and username.
* **Message Sending and Receiving**: Supports real-time messages ('chat') and delayed messages ('schat').

## Command Format

* **Connect to Server**:
  ```
  connect <IP> <Port> <Username>
  ```
* **Send Message**：
   ```
   chat <Username> "Message"
   ```
* **Send Delayed Message**：
   ```
   schat <Username> <WaitTime> "Message"
   ```
* **Disconnect**：
   ```
   bye
   ```


## Threading and Synchronization

Uses 'mutex' to protect the 'clients' list and 'whiteboard', ensuring thread safety.


## Error Handling  

- Handle invalid command formats  
- Handle cases where the user does not exist or is offline  
- Handle duplicate usernames  
