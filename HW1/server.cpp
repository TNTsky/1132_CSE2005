#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <map>
#include <set>
#include <sys/socket.h>
#include <pthread.h>
#include <unistd.h>
#include <cstring>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <ctime>

using namespace std;


#define PORT 1234
#define MAX_CLIENTS 10

// save client data
struct ClientData {
    int socket;
    sockaddr_in address;
};

// whiteboard content
string whiteboard;
pthread_mutex_t whiteboard_mutex = PTHREAD_MUTEX_INITIALIZER;
// lock for client list
pthread_mutex_t clients_mutex = PTHREAD_MUTEX_INITIALIZER;

// save client socket and username
map<int, string> clients;
// save all usernames, including offline users
set<string> all_usernames;

string get_current_time() {
    time_t now = time(nullptr);
    struct tm *timeinfo = localtime(&now);
    char buffer[80];
    strftime(buffer, sizeof(buffer), "%Y %B %d, %H:%M:%S", timeinfo);
    return string(buffer);
}

// broadcast message to all clients except the sender
void broadcast_message(const string& message, int sender_socket) {
    pthread_mutex_lock(&clients_mutex);
    for (map<int, string>::iterator it = clients.begin(); it != clients.end(); ++it) {
        if (it->first != sender_socket) {  // without sender
            send(it->first, message.c_str(), message.length(), 0);
        }
    }
    pthread_mutex_unlock(&clients_mutex);
}

// handle client connection
void* handle_client(void* arg) {
    ClientData* client_data = (ClientData*)arg;
    int client_socket = client_data->socket;
    sockaddr_in client_addr = client_data->address;
    delete client_data; 
    string username = "";
    char buffer[1024];

    while (true) {
        memset(buffer, 0, sizeof(buffer));
        int bytes_received = recv(client_socket, buffer, sizeof(buffer), 0);  // get data from client
        if (bytes_received <= 0) {  // if client disconnected
            break;
        }

        string message(buffer);
        stringstream iss(message);
        string command;
        iss >> command; // get command type

        if (command == "connect") {
            iss >> ws;
            iss >> username;
            bool same_name = false;
            // check if username is already used
            for (auto it : clients) {
                if (it.second == username) {
                    send(client_socket, "This name is already in use.", 30, 0);
                    // print the IP and port of the client trying to connect with the same name
                    string ip = inet_ntoa(client_addr.sin_addr);
                    int port = ntohs(client_addr.sin_port);
                    cout << ip << "/" << port << " tried to connect with the same name: " << username << endl;
                    same_name = true;
                    username = "";
                    break;
                }
            }
            if (same_name) {
                break;
            }
            pthread_mutex_lock(&clients_mutex);
            all_usernames.insert(username);  // add to all usernames set
            clients[client_socket] = username;  // add to clients map
            pthread_mutex_unlock(&clients_mutex);

            send(client_socket, "OK", 2, 0);  // respond connect success to client
            string ip = inet_ntoa(client_addr.sin_addr);
            int port = ntohs(client_addr.sin_port);

            // boardcast new user to all clients
            string response = "<User " + username + " is on-line, socket address: " + ip + "/" + to_string(port) + ">";
            cout << response << endl;
            broadcast_message(response, client_socket);
        } 
        else if (command == "bye") {  // disconnect command
            break;
        } 
        else if (command == "chat") {
            string target_user;
            int wait_time;
            string chat_message;
            iss >> target_user;
            iss >> wait_time;
            iss >> ws;
            getline(iss, chat_message);
            int target_socket = -1;
            pthread_mutex_lock(&clients_mutex);
            
            // check if target user exists
            if (all_usernames.find(target_user) == all_usernames.end()) {
                string response = "<User " + target_user + " does not exist.>";
                send(client_socket, response.c_str(), response.length(), 0);
                pthread_mutex_unlock(&clients_mutex);
                continue;
            }
            
            // check if target user is online
            bool user_online = false;
            for (auto it : clients) {
                if (it.second == target_user) {
                    target_socket = it.first;
                    user_online = true;
                    break;
                }
            }
            
            if (user_online) {
                // lock whiteboard mutex
                pthread_mutex_lock(&whiteboard_mutex);
                if (wait_time)
                    cout << "[" << get_current_time() << "] " << clients[client_socket] << " is using the whiteboard for " << wait_time << " seconds." << endl;
                else
                    cout << "[" << get_current_time() << "] " << clients[client_socket] << " is using the whiteboard." << endl;
                
                // update whiteboard content
                whiteboard = "<To " + target_user + "> " + chat_message;
                cout << whiteboard << endl;
                
                // send message to target user
                string response = "<From " + clients[client_socket] + "> " + chat_message;
                send(target_socket, response.c_str(), response.length(), 0);
                
                sleep(wait_time);  // wait for the specified time
                pthread_mutex_unlock(&whiteboard_mutex);  // unlock whiteboard mutex
            } else {  // if target user is offline
                string response = "<User " + target_user + " is off-line.>";
                send(client_socket, response.c_str(), response.length(), 0);
            }
            pthread_mutex_unlock(&clients_mutex);
        }
    }
    
    // if user disconnected, remove from clients map
    if (username != "") {
        string response = "<User " + username + " is off-line.>";
        cout << response << endl;
        broadcast_message(response, client_socket);  // broadcast to all clients
        
        pthread_mutex_lock(&clients_mutex);
        clients.erase(client_socket);
        pthread_mutex_unlock(&clients_mutex);
    }
    
    close(client_socket);  // close client socket
    pthread_exit(NULL);    // exit thread
}

int main() {
    // create socket
    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    // set server address structure
    sockaddr_in server_addr = {AF_INET, htons(PORT), INADDR_ANY};
    
    if (server_socket < 0) {  // check if socket creation is successful
        cerr << "Failed to create socket" << endl;
        return -1;
    }
    
    // set socket options
    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    // bind socket to address
    if (bind(server_socket, (sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        cerr << "Failed to bind socket" << endl;
        close(server_socket);
        return -1;
    }
    
    // start listening for incoming connections
    if (listen(server_socket, MAX_CLIENTS) < 0) {
        cerr << "Failed to listen on socket" << endl;
        close(server_socket);
        return -1;
    }
    
    cout << "Server started on port " << PORT << "...\n";  // print server start message

    // accept incoming connections in a loop
    while (true) {
        sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        // aaccept a new client connection
        int client_socket = accept(server_socket, (sockaddr*)&client_addr, &client_len);
    
        if (client_socket < 0) {  // check if accept is successful
            cerr << "Failed to accept client connection" << endl;
            continue;
        }
        
        // use to store client data
        ClientData* client_data = new ClientData{client_socket, client_addr};
    
        // create a new thread to handle the client
        pthread_t tid;
        pthread_create(&tid, NULL, handle_client, (void*)client_data);
        pthread_detach(tid);  // detach the thread to avoid memory leak
    }

    close(server_socket);  // close server socket
    return 0;
}