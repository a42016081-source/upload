#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <signal.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <netinet/udp.h>
#include <arpa/inet.h>
#include <sys/time.h>
#include <curl/curl.h>
#include <json-c/json.h>

/* Configuration constants */
#define MAX_THREADS 16
#define SOCKETS_PER_THREAD 4
#define MEMORY_POOL_SIZE 1024
#define BUFFER_SIZE 2048
#define MAX_PAYLOAD_SIZE 1500
#define API_URL "https://soul-api.kumarankush71178.workers.dev/api/soul?keys=e99a96ee1732cd1c3b21adbd3d5b4c4a519290fff90ead58acc3199aa575e7d0"
#define MAX_PAYLOADS 3

/* Session configuration */
typedef struct {
    char target_ip[64];
    uint16_t target_port;
    uint32_t duration;
    char payloads[MAX_PAYLOADS][MAX_PAYLOAD_SIZE * 2 + 1]; // Hex strings
    uint8_t payload_bins[MAX_PAYLOADS][MAX_PAYLOAD_SIZE];  // Binary data
    size_t payload_lens[MAX_PAYLOADS];
    bool active;
} session_config_t;

/* Memory pool for buffer reuse */
typedef struct memory_block {
    uint8_t data[BUFFER_SIZE];
    struct memory_block *next;
    bool in_use;
} memory_block_t;

typedef struct {
    memory_block_t *blocks;
    pthread_mutex_t lock;
    size_t total_blocks;
    size_t available;
} memory_pool_t;

/* Thread worker context */
typedef struct {
    int thread_id;
    int sockets[SOCKETS_PER_THREAD];
    session_config_t *session;
    uint64_t packets_sent;
    uint64_t bytes_sent;
    bool running;
    pthread_t thread;
} worker_context_t;

/* Global statistics */
typedef struct {
    uint64_t total_packets;
    uint64_t total_bytes;
    time_t start_time;
    time_t end_time;
    pthread_mutex_t lock;
} stats_t;

/* Global control */
extern volatile sig_atomic_t g_running;
extern stats_t g_stats;
extern memory_pool_t g_memory_pool;

/* Function declarations */

/* utils.c */
char* fetch_api_data(const char *url);
bool parse_session_config(const char *json_str, session_config_t *config);
void log_message(const char *level, const char *format, ...);
double get_time_diff(struct timeval *start, struct timeval *end);

/* payload.c */
bool hex_to_binary(const char *hex, uint8_t *binary, size_t *bin_len);
void convert_payloads(session_config_t *config);
uint8_t* get_next_payload(session_config_t *config, size_t *len);

/* memory.c */
bool init_memory_pool(memory_pool_t *pool, size_t num_blocks);
memory_block_t* allocate_buffer(memory_pool_t *pool);
void release_buffer(memory_pool_t *pool, memory_block_t *block);
void destroy_memory_pool(memory_pool_t *pool);

/* socket.c */
int create_udp_socket(void);
bool send_udp_packet(int sockfd, const char *ip, uint16_t port, 
                     const uint8_t *payload, size_t payload_len);
void close_socket(int sockfd);

/* thread.c */
bool start_workers(worker_context_t *workers, int num_workers, session_config_t *session);
void stop_workers(worker_context_t *workers, int num_workers);
void* worker_thread(void *arg);

#endif /* COMMON_H */
