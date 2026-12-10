#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/select.h>

#define PORT 8080

volatile sig_atomic_t was_sighup = 0;

static void sighup_handler(int sig) {
    was_sighup = 1;
}

int main() {
    int server_fd, client_fd = -1;
    struct sockaddr_in address;
    int opt = 1;
    char buffer[1024];


    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("socket");
        exit(EXIT_FAILURE);
    }


    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

 
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("bind");
        close(server_fd);
        exit(EXIT_FAILURE);
    }


    if (listen(server_fd, 16) == -1) {
        perror("listen");
        close(server_fd);
        exit(EXIT_FAILURE);
    }


    struct sigaction action;
    memset(&action, 0, sizeof(action));
    action.sa_handler = sighup_handler;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;
    if (sigaction(SIGHUP, &action, NULL) == -1) {
        perror("sigaction");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

   
    sigset_t blocked_mask, original_mask;
    sigemptyset(&blocked_mask);
    sigaddset(&blocked_mask, SIGHUP);
    if (sigprocmask(SIG_BLOCK, &blocked_mask, &original_mask) == -1) {
        perror("sigprocmask");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    printf("Server started on port %d. PID: %d\n", PORT, getpid());

   
    while (1) {
        fd_set read_fds;
        FD_ZERO(&read_fds);
        FD_SET(server_fd, &read_fds);
        
        int max_fd = server_fd;
        if (client_fd != -1) {
            FD_SET(client_fd, &read_fds);
            if (client_fd > max_fd) max_fd = client_fd;
        }


        int ready = pselect(max_fd + 1, &read_fds, NULL, NULL, NULL, &original_mask);

        if (ready == -1) {
            if (errno == EINTR) {
                if (was_sighup) {
                    printf("Signal SIGHUP received!\n");
                    was_sighup = 0;
                }
                continue;
            } else {
                perror("pselect");
                break;
            }
        }


        if (FD_ISSET(server_fd, &read_fds)) {
            int new_fd = accept(server_fd, NULL, NULL);
            if (new_fd >= 0) {
                if (client_fd == -1) {
                    client_fd = new_fd;
                    printf("New connection accepted and left open (fd=%d)\n", new_fd);
                } else {
                    printf("New connection accepted but closed immediately (already have one active).\n");
                    close(new_fd);
                }
            }
        }


        if (client_fd != -1 && FD_ISSET(client_fd, &read_fds)) {
            ssize_t bytes = recv(client_fd, buffer, sizeof(buffer), 0);
            if (bytes > 0) {
                printf("Received %zd bytes from client\n", bytes);
            } else if (bytes == 0) {
                printf("Client disconnected\n");
                close(client_fd);
                client_fd = -1;
            } else {
                perror("recv");
                close(client_fd);
                client_fd = -1;
            }
        }
    }

 
    if (client_fd != -1) close(client_fd);
    close(server_fd);
    sigprocmask(SIG_SETMASK, &original_mask, NULL);
    
    return 0;
}