#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define SERVER_IP "127.0.0.1"
// For a server on a different machine, 
// Replace 127.0.0.1 with your server's actual local IP address
#define SERVER_IP "192.168.1.15" 
#define PORT 8080
#define BUFFER_SIZE 1024

int main() {
    int sock = 0;
    struct sockaddr_in serv_addr;
    char buffer[BUFFER_SIZE] = {0};
    char user_input[BUFFER_SIZE] = {0};

    // Create socket
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        printf("\n Socket creation error \n");
        return -1;
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);

    if (inet_pton(AF_INET, SERVER_IP, &serv_addr.sin_addr) <= 0) {
        printf("\nInvalid address / Address not supported \n");
        return -1;
    }

    // Connect to server
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        printf("\nConnection Failed. Is the server running on 127.0.0.1:%d?\n", PORT);
        return -1;
    }

    printf("Connected to Verification Server.\n\n");

    // Communication loop
    while (1) {
        memset(buffer, 0, BUFFER_SIZE);
        ssize_t bytes_received = read(sock, buffer, BUFFER_SIZE - 1);

        if (bytes_received <= 0) {
            printf("\nServer disconnected.\n");
            break;
        }

        buffer[bytes_received] = '\0';

        // Check response type protocol prefix
        if (strncmp(buffer, "PROMPT ", 7) == 0) {
            // Print prompt text (strip prefix)
            printf("%s", buffer + 7);
            fflush(stdout);

            // Read user input from stdin
            if (fgets(user_input, sizeof(user_input), stdin) != NULL) {
                send(sock, user_input, strlen(user_input), 0);
            }
        } else if (strncmp(buffer, "INFO ", 5) == 0) {
            printf("[INFO] %s", buffer + 5);
        } else if (strncmp(buffer, "SUCCESS ", 8) == 0) {
            printf("\n\033[1;32m[+] %s\033[0m\n", buffer + 8);
            break;
        } else if (strncmp(buffer, "FAIL ", 5) == 0) {
            printf("\n\033[1;31m[-] %s\033[0m\n", buffer + 5);
            break;
        } else {
            printf("%s", buffer);
        }
    }

    close(sock);
    return 0;
}
