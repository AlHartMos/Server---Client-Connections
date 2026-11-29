#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <pthread.h>

#define PORT 8080
#define BUFFER_SIZE 1024
#define NUM_QUESTIONS 3
#define NUM_USERS 3

typedef struct {
    char username[32];
    char password[32];
    char questions[NUM_QUESTIONS][128];
    char answers[NUM_QUESTIONS][64];
} UserRecord;

// Multi-user database containing records for 3 clients
UserRecord user_db[NUM_USERS] = {
    {
        .username = "bran",
        .password = "secret123",
        .questions = {
            "What is the name of your first pet?",
            "What city were you born in?",
            "What is your favorite programming language?"
        },
        .answers = {
            "rex",
            "madrid",
            "c"
        }
    },
    {
        .username = "alice",
        .password = "wonderland456",
        .questions = {
            "What was the make of your first car?",
            "What is your favorite book?",
            "What was your high school mascot?"
        },
        .answers = {
            "toyota",
            "hobbit",
            "eagles"
        }
    },
    {
        .username = "bob",
        .password = "builder789",
        .questions = {
            "What is your favorite food?",
            "What street did you grow up on?",
            "What is your favorite movie?"
        },
        .answers = {
            "pizza",
            "main",
            "matrix"
        }
    }
};

void trim_newline(char *str) {
    size_t len = strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r')) {
        str[--len] = '\0';
    }
}

int send_and_receive(int socket, const char *to_send, char *buffer, size_t buf_size) {
    if (send(socket, to_send, strlen(to_send), 0) < 0) return 0;
    memset(buffer, 0, buf_size);
    ssize_t bytes_read = read(socket, buffer, buf_size - 1);
    if (bytes_read <= 0) return 0;
    buffer[bytes_read] = '\0';
    trim_newline(buffer);
    return 1;
}

// Fisher-Yates shuffle to randomize question order
void shuffle_indices(int *array, int n) {
    for (int i = n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int temp = array[i];
        array[i] = array[j];
        array[j] = temp;
    }
}

// Function executed by each client handling thread
void *handle_client_thread(void *arg) {
    int client_fd = *(int *)arg;
    free(arg); // Free dynamically allocated socket descriptor container

    // Seed per-thread random generator with current time + thread ID
    srand((unsigned int)(time(NULL) ^ (unsigned long)pthread_self()));

    char input_user[32];
    char input_pass[32];

    printf("[Thread %lu] Handling new client connection on socket %d\n", (unsigned long)pthread_self(), client_fd);

    // Step 1: Request Username
    if (!send_and_receive(client_fd, "PROMPT Enter Username: ", input_user, sizeof(input_user))) {
        printf("[Thread %lu] Client disconnected during username prompt.\n", (unsigned long)pthread_self());
        close(client_fd);
        pthread_exit(NULL);
    }

    // Step 2: Request Password
    if (!send_and_receive(client_fd, "PROMPT Enter Password: ", input_pass, sizeof(input_pass))) {
        printf("[Thread %lu] Client disconnected during password prompt.\n", (unsigned long)pthread_self());
        close(client_fd);
        pthread_exit(NULL);
    }

    // Find user in database
    int user_idx = -1;
    for (int i = 0; i < NUM_USERS; i++) {
        if (strcmp(input_user, user_db[i].username) == 0 && strcmp(input_pass, user_db[i].password) == 0) {
            user_idx = i;
            break;
        }
    }

    if (user_idx == -1) {
        char *fail_msg = "FAIL Login failed: Invalid username or password.\n";
        send(client_fd, fail_msg, strlen(fail_msg), 0);
        printf("[Thread %lu] Failed login attempt for username: %s\n", (unsigned long)pthread_self(), input_user);
        close(client_fd);
        pthread_exit(NULL);
    }

    UserRecord *user = &user_db[user_idx];
    printf("[Thread %lu] User '%s' successfully authenticated login.\n", (unsigned long)pthread_self(), user->username);

    // Step 3: Prepare randomized order for questions
    int q_order[NUM_QUESTIONS];
    for (int i = 0; i < NUM_QUESTIONS; i++) {
        q_order[i] = i;
    }
    shuffle_indices(q_order, NUM_QUESTIONS);

    // Step 4: Conduct randomized 3-question identity check
    int correct_count = 0;
    for (int i = 0; i < NUM_QUESTIONS; i++) {
        int q_idx = q_order[i]; // Pick randomized index
        char question_prompt[BUFFER_SIZE];

        if (i == 0) {
            snprintf(question_prompt, sizeof(question_prompt), 
                     "PROMPT Welcome %s! Answer 3 security questions (random order) to verify identity.\n\n[%d/%d] %s ", 
                     user->username, i + 1, NUM_QUESTIONS, user->questions[q_idx]);
        } else {
            snprintf(question_prompt, sizeof(question_prompt), 
                     "PROMPT [%d/%d] %s ", 
                     i + 1, NUM_QUESTIONS, user->questions[q_idx]);
        }

        char client_answer[64];
        if (!send_and_receive(client_fd, question_prompt, client_answer, sizeof(client_answer))) {
            printf("[Thread %lu] User '%s' disconnected during verification.\n", (unsigned long)pthread_self(), user->username);
            close(client_fd);
            pthread_exit(NULL);
        }

        if (strcasecmp(client_answer, user->answers[q_idx]) == 0) {
            correct_count++;
        }
    }

    // Evaluate verification result
    if (correct_count == NUM_QUESTIONS) {
        char *success = "SUCCESS Identity verified successfully! Access granted.\n";
        send(client_fd, success, strlen(success), 0);
        printf("[Thread %lu] User '%s' VERIFIED successfully (3/3).\n", (unsigned long)pthread_self(), user->username);
    } else {
        char fail_eval[BUFFER_SIZE];
        snprintf(fail_eval, sizeof(fail_eval), "FAIL Identity verification failed for '%s'. Score: %d/%d correct.\n", user->username, correct_count, NUM_QUESTIONS);
        send(client_fd, fail_eval, strlen(fail_eval), 0);
        printf("[Thread %lu] User '%s' VERIFICATION FAILED (%d/3).\n", (unsigned long)pthread_self(), user->username, correct_count);
    }

    close(client_fd);
    pthread_exit(NULL);
}

int main() {
    int server_fd;
    struct sockaddr_in address;
    int opt = 1;

    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        perror("setsockopt failed");
        exit(EXIT_FAILURE);
    }

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = inet_addr("127.0.0.1"); // Localhost for simulation
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }

    if (listen(server_fd, 10) < 0) {
        perror("Listen failed");
        exit(EXIT_FAILURE);
    }

    printf("====================================================\n");
    printf(" Multi-threaded Verification Server (127.0.0.1:%d)\n", PORT);
    printf(" Supporting %d registered client accounts simultaneously.\n", NUM_USERS);
    printf(" Security questions will be served in randomized order.\n");
    printf("====================================================\n");

    while (1) {
        struct sockaddr_in client_addr;
        socklen_t addrlen = sizeof(client_addr);
        int *new_socket = malloc(sizeof(int));
        
        if ((*new_socket = accept(server_fd, (struct sockaddr *)&client_addr, &addrlen)) < 0) {
            perror("Accept failed");
            free(new_socket);
            continue;
        }

        // Spawn thread for simultaneous connection handling
        pthread_t thread_id;
        if (pthread_create(&thread_id, NULL, handle_client_thread, new_socket) != 0) {
            perror("Failed to create thread");
            close(*new_socket);
            free(new_socket);
        } else {
            pthread_detach(thread_id); // Auto-reclaim memory on thread termination
        }
    }

    close(server_fd);
    return 0;
}
