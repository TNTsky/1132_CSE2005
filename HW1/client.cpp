#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <pthread.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <cstring>

using namespace std;

// client socket
int clientSck;
// connection status
bool isConnected = false;
string username;

// receive messages from server
void* receive_messages(void* arg) {
    char buffer[1024];
    while (true) {
        memset(buffer, 0, sizeof(buffer));
        int bytes_received = recv(clientSck, buffer, sizeof(buffer), 0);
        if (bytes_received <= 0) {  // disconnected from server
            cout << "\r\33[K" << "Disconnected from server.\n> " << flush;  // remove current line and show disconnection message
            close(clientSck);
            isConnected = false;
            pthread_exit(NULL);  // exit thread
        }
        cout << "\r\33[K" << buffer << "\n> " << flush;
    }
    return NULL;
}

int connect_to_server(const string& ip, int port, const string& name) {
    // create socket
    clientSck = socket(AF_INET, SOCK_STREAM, 0);
    if (clientSck == -1) {  // check socket creation
        cerr << "Socket creation failed.\n";
        return -1;
    }

    // set server address structure
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;  // use IPv4
    server_addr.sin_port = htons(port);  // set server port
    server_addr.sin_addr.s_addr = inet_addr(ip.c_str()); // convert IP address from string to binary form

    // connect to server
    if (connect(clientSck, (struct sockaddr*)&server_addr, sizeof(server_addr)) == -1) {
        cerr << "Connection failed. Please check the server address and port.\n";
        close(clientSck);
        return -1;
    }

    // send connection message to server
    string connect_msg = "connect " + name;
    send(clientSck, connect_msg.c_str(), connect_msg.length(), 0);

    char buffer[256];
    memset(buffer, 0, sizeof(buffer));
    recv(clientSck, buffer, sizeof(buffer), 0);

    // check connection response
    if (string(buffer) == "OK") {
        isConnected = true;
        username = name;
        cout << "Connected to server as " << username << ".\n";
    } else {
        cout << string(buffer) << "\n";
        close(clientSck);
        return -1;
    }

    // create a thread to receive messages from server
    pthread_t recv_thread;
    pthread_create(&recv_thread, NULL, receive_messages, NULL);
    pthread_detach(recv_thread);

    return 0;
}

int main() {
    cout << "Client is running...\n";  // start message

    while (true) {
        cout << "> ";
        string input;
        getline(cin, input);
        stringstream iss(input);
        string command, temp;
        iss >> command;  // get command type
        vector<string> tokens;

        while (iss >> temp) {
            tokens.push_back(temp);
        }

        if (command == "connect") {
            if (tokens.size() != 3) {
                cout << "<nvalid format. Use: connect <ip> <port> <name>\n";
                continue;
            }
            if (isConnected) {  // check if already connected
                cout << "Already connected.\n";
                continue;
            }

            string ip = tokens[0];
            int port = stoi(tokens[1]);
            string name = tokens[2];

            connect_to_server(ip, port, name);
        } 
        else if (command == "chat"|| command == "schat") {
            if (!isConnected) { 
                cout << "Please use 'connect' command to connect to the server first.\n";
                continue;
            }
            string target_user;
            string message;
            stringstream ss(input);
            ss >> command >> target_user;
            string wait_time = "0";  // default wait time for chat command
            
            // check the command format
            if (command == "chat") {
                if (tokens.size() < 2) {
                    cout << "Invalid format. Use: chat <username> \"message\"\n";
                    continue;
                }
            }
            else if (command == "schat") {
                if (tokens.size() < 3 ){
                    cout << "Invalid format. Use: schat <username> <wait(second)> \"message\"\n";
                    continue;
                }
                ss >> wait_time;
            }
            ss >> ws;  // ignore leading whitespace
            getline(ss, message);
            
            // check if the target user is valid
            if (target_user == username) {
                cout << "Why are you sending a message to yourself?\n";
                continue;
            }
            
            // remove trailing whitespace from message
            while (!message.empty() && isspace(message.back())) {
                message.pop_back();
            }

            // check if the message is enclosed in quotes
            if (message.empty() || message.front() != '"' || message.back() != '"') {
                cout << "Invalid format. Use: chat <username> \"message\"\n";
                continue;
            }
            message = message.substr(1, message.length() - 2);  // remove quotes
            
            // check if the message is empty
            if (message.empty()) {
                cout << "Where is your message?\n";
                continue;
            }
            
            string finalMessage = "chat " + target_user + " "+ wait_time + " " + message;
            send(clientSck, finalMessage.c_str(), finalMessage.length(), 0);
        }   
        else if (command == "bye") {
            if (!isConnected) {
                cout << "Please use 'connect' command to connect to the server first.\n";
                continue;
            }

            string byeMessage = "bye";
            send(clientSck, byeMessage.c_str(), byeMessage.length(), 0);
        }
        // invalid command
        else
            puts("Invalid command. Use 'connect', 'chat', 'schat', or 'bye'.");
    }
    return 0;
}