#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <ctime>
#include <thread>
#include <mutex>
#include <csignal>
#include <sstream>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <cstring>

using namespace std;

// Socket path for IPC.
const char* SOCKET_PATH = "/tmp/daemon.sock";

// In-memory data store (a map keeps it sorted and unique).
map<int, time_t> data_store;

// A mutex to protect our data from concurrent access.
mutex data_mutex;

// Handles each client connection in its own thread.
void handle_client(int client_socket) {
    char buffer[1024];
    while (true) {
        memset(buffer, 0, sizeof(buffer));

        // Read commands from the client.
        ssize_t bytes_read = ::read(client_socket, buffer, sizeof(buffer) - 1);
        if (bytes_read <= 0) {
            // Client disconnected or an error happened.
            if (bytes_read == 0) cout << "Client disconnected." << endl;
            else perror("read");
            
            ::close(client_socket);
            return;
        }

        stringstream ss(buffer);
        string cmd;
        ss >> cmd;
        string response;

        if (cmd == "INSERT") {
            int num;
            if (ss >> num) {
                lock_guard<mutex> lock(data_mutex);
                if (data_store.find(num) == data_store.end()) {
                    data_store[num] = time(nullptr);
                    response = "Inserted " + to_string(num) + "\n";
                } else {
                    response = "Error: Number " + to_string(num) + " already exists.\n";
                }
            } else {
                response = "Error: Invalid number for INSERT.\n";
            }
        } else if (cmd == "DELETE") {
            int num;
            if (ss >> num) {
                lock_guard<mutex> lock(data_mutex);
                if (data_store.erase(num)) {
                    response = "Deleted " + to_string(num) + "\n";
                } else {
                    response = "Error: Number " + to_string(num) + " not found.\n";
                }
            } else {
                response = "Error: Invalid number for DELETE.\n";
            }
        } else if (cmd == "PRINT") {
            lock_guard<mutex> lock(data_mutex);
            if (data_store.empty()) {
                response = "Data store is empty.\n";
            } else {
                stringstream response_ss;
                for (const auto& pair : data_store) {
                    response_ss << pair.first << " (Timestamp: " << pair.second << ")\n";
                }
                response = response_ss.str();
            }
        } else if (cmd == "DELETE_ALL") {
            lock_guard<mutex> lock(data_mutex);
            data_store.clear();
            response = "All numbers deleted.\n";
        } else if (cmd == "FIND") {
            int num;
            if (ss >> num) {
                lock_guard<mutex> lock(data_mutex);
                if (data_store.count(num)) {
                    response = "Number " + to_string(num) + " is in the store.\n";
                } else {
                    response = "Number " + to_string(num) + " is not in the store.\n";
                }
            } else {
                response = "Error: Invalid number for FIND.\n";
            }
        } else {
            response = "Error: Unknown command.\n";
        }

        // Send a response back to the client.
        if (::write(client_socket, response.c_str(), response.length()) < 0) {
            perror("write");
            ::close(client_socket);
            return;
        }
    }
}

// Cleans up the socket file on shutdown (Ctrl+C).
void signal_handler(int signum) {
    cout << "\nCaught signal " << signum << ". Shutting down." << endl;
    ::unlink(SOCKET_PATH);
    exit(signum);
}

int main() {
    // Register the signal handler.
    ::signal(SIGINT, signal_handler);
    ::signal(SIGTERM, signal_handler);

    // --- Daemonization ---
    pid_t pid = ::fork();
    if (pid < 0) {
        perror("fork");
        return 1;
    }
    // Parent exits, leaving the child to run in the background.
    if (pid > 0) {
        cout << "Daemon started with PID: " << pid << endl;
        return 0;
    }

    // Detach from the terminal.
    if (::setsid() < 0) {
        perror("setsid");
        return 1;
    }
    
    // Change to the root directory.
    if (::chdir("/") < 0) {
        perror("chdir");
        return 1;
    }

    // Close standard file descriptors.
    ::close(STDIN_FILENO);
    ::close(STDOUT_FILENO);
    ::close(STDERR_FILENO);

    // --- Server Setup ---
    int server_socket = ::socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_socket < 0) return 1; // Cannot use perror here.

    struct sockaddr_un server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sun_family = AF_UNIX;
    strncpy(server_addr.sun_path, SOCKET_PATH, sizeof(server_addr.sun_path) - 1);

    // Clean up any old socket file.
    ::unlink(SOCKET_PATH);

    // Bind the socket to the path.
    if (::bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        ::close(server_socket);
        return 1;
    }

    // Listen for incoming connections.
    if (::listen(server_socket, 5) < 0) {
        ::close(server_socket);
        return 1;
    }

    // Main server loop to accept clients.
    while (true) {
        int client_socket = ::accept(server_socket, NULL, NULL);
        if (client_socket < 0) continue;
        
        // Create a new thread for each client and detach it.
        thread(handle_client, client_socket).detach();
    }

    // Cleanup.
    ::close(server_socket);
    ::unlink(SOCKET_PATH);
    return 0;
}


