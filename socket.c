#include "common.h"
#include <fcntl.h>

/* Create optimized UDP socket */
int create_udp_socket(void) {
    int sockfd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sockfd < 0) {
        log_message("ERROR", "Failed to create socket: %s", strerror(errno));
        return -1;
    }
    
    /* Set socket options for performance */
    int reuse = 1;
    if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        log_message("WARN", "Failed to set SO_REUSEADDR: %s", strerror(errno));
    }
    
    /* Enable port reuse for multiple sockets */
    if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEPORT, &reuse, sizeof(reuse)) < 0) {
        log_message("WARN", "Failed to set SO_REUSEPORT: %s", strerror(errno));
    }
    
    /* Set send buffer size */
    int sndbuf = 1024 * 1024; // 1MB
    if (setsockopt(sockfd, SOL_SOCKET, SO_SNDBUF, &sndbuf, sizeof(sndbuf)) < 0) {
        log_message("WARN", "Failed to set SO_SNDBUF: %s", strerror(errno));
    }
    
    /* Set non-blocking mode */
    int flags = fcntl(sockfd, F_GETFL, 0);
    if (flags >= 0) {
        if (fcntl(sockfd, F_SETFL, flags | O_NONBLOCK) < 0) {
            log_message("WARN", "Failed to set non-blocking: %s", strerror(errno));
        }
    }
    
    return sockfd;
}

/* Send UDP packet to target */
bool send_udp_packet(int sockfd, const char *ip, uint16_t port, 
                     const uint8_t *payload, size_t payload_len) {
    struct sockaddr_in dest_addr;
    memset(&dest_addr, 0, sizeof(dest_addr));
    
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = htons(port);
    
    if (inet_pton(AF_INET, ip, &dest_addr.sin_addr) <= 0) {
        return false;
    }
    
    ssize_t sent = sendto(sockfd, payload, payload_len, 0,
                         (struct sockaddr *)&dest_addr, sizeof(dest_addr));
    
    if (sent < 0) {
        /* EAGAIN/EWOULDBLOCK are expected with non-blocking sockets */
        if (errno != EAGAIN && errno != EWOULDBLOCK) {
            return false;
        }
        return true; // Consider it successful, just queued
    }
    
    return (size_t)sent == payload_len;
}

/* Close socket */
void close_socket(int sockfd) {
    if (sockfd >= 0) {
        close(sockfd);
    }
}
