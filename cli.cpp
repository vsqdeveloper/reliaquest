#include <iostream>
#include <string>
#include <stdexcept>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <cstring>

using namespace std;

// The socket path must match the daemon's.
const char* SOCKET_PATH = "/tmp/daemon.sock";

// Connects to the daemon's socket.
int connect_to_daemon() {
    int sock = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket");
        return -1;
    }

    struct sockaddr_un server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sun_family = AF_UNIX;
    strncpy(server_addr.sun_path, SOCKET_PATH, sizeof(server_addr.sun_path) - 1);

    if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect");
        close(sock);
        return -1;
    }
    return sock;
}

// Sends a command and prints the response from the daemon.
void send_command(int sock, const string& command) {
    if (write(sock, command.c_str(), command.length()) < 0) {
        perror("write");
        return;
    }

    char buffer[4096] = {0};
    if (read(sock, buffer, sizeof(buffer) - 1) < 0) {
        perror("read");
        return;
    }
    cout << "Daemon response:\n" << buffer << endl;
}

// Gets a positive integer from the user.
int get_positive_integer() {
    int num;
    string input;
    while (true) {
        cout << "Enter a positive number: ";
        cin >> input;
        try {
            num = stoi(input);
            if (num > 0) return num;
            
            cout << "Error: Please enter a positive number." << endl;
        } catch (const exception&) {
            cout << "Error: Invalid input. Please enter a number." << endl;
        }
    }
}

void print_menu() {
    cout << "\n--- CLI Menu ---\n";
    cout << "1. Insert a number\n";
    cout << "2. Delete a number\n";
    cout << "3. Print all numbers\n";
    cout << "4. Delete all numbers\n";
    cout << "5. Find a number\n";
    cout << "6. Exit\n";
    cout << "Enter your choice: ";
}

int main() {
    int sock = connect_to_daemon();
    if (sock < 0) {
        cerr << "Error: Could not connect to the daemon. Is it running?" << endl;
        return 1;
    }

    string choice;
    while (true) {
        print_menu();
        cin >> choice;

        if (choice == "1") {
            send_command(sock, "INSERT " + to_string(get_positive_integer()));
        } else if (choice == "2") {
            send_command(sock, "DELETE " + to_string(get_positive_integer()));
        } else if (choice == "3") {
            send_command(sock, "PRINT");
        } else if (choice == "4") {
            send_command(sock, "DELETE_ALL");
        } else if (choice == "5") {
            send_command(sock, "FIND " + to_string(get_positive_integer()));
        } else if (choice == "6") {
            cout << "Exiting." << endl;
            break;
        } else {
            cout << "Invalid choice. Please try again." << endl;
        }
    }

    close(sock);
    return 0;
}


