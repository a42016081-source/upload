#include "common.h"
#include <stdarg.h>

/* Global running flag */
volatile sig_atomic_t g_running = 1;
stats_t g_stats = {0};
memory_pool_t g_memory_pool = {0};

/* Signal handler */
void signal_handler(int signum) {
    (void)signum;
    g_running = 0;
    log_message("INFO", "Received interrupt signal, shutting down...");
}

/* Initialize statistics */
void init_stats(void) {
    pthread_mutex_init(&g_stats.lock, NULL);
    g_stats.total_packets = 0;
    g_stats.total_bytes = 0;
    g_stats.start_time = time(NULL);
}

/* Update statistics */
void update_stats(uint64_t packets, uint64_t bytes) {
    pthread_mutex_lock(&g_stats.lock);
    g_stats.total_packets += packets;
    g_stats.total_bytes += bytes;
    pthread_mutex_unlock(&g_stats.lock);
}

/* Print statistics */
void print_stats(void) {
    pthread_mutex_lock(&g_stats.lock);
    time_t now = time(NULL);
    double duration = difftime(now, g_stats.start_time);
    
    printf("\n=== Statistics ===\n");
    printf("Duration: %.0f seconds\n", duration);
    printf("Total Packets: %lu\n", g_stats.total_packets);
    printf("Total Bytes: %lu (%.2f MB)\n", g_stats.total_bytes, 
           (double)g_stats.total_bytes / (1024.0 * 1024.0));
    
    if (duration > 0) {
        printf("Packets/sec: %.2f\n", (double)g_stats.total_packets / duration);
        printf("Throughput: %.2f MB/s\n", 
               ((double)g_stats.total_bytes / (1024.0 * 1024.0)) / duration);
    }
    printf("==================\n");
    pthread_mutex_unlock(&g_stats.lock);
}

/* Main function */
int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    
    session_config_t session = {0};
    worker_context_t workers[MAX_THREADS] = {0};
    int num_workers = MAX_THREADS;
    
    /* Setup signal handlers */
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    log_message("INFO", "UDP Traffic Generator Starting...");
    
    /* Initialize statistics */
    init_stats();
    
    /* Initialize memory pool */
    if (!init_memory_pool(&g_memory_pool, MEMORY_POOL_SIZE)) {
        log_message("ERROR", "Failed to initialize memory pool");
        pthread_mutex_destroy(&g_stats.lock);
        return 1;
    }
    log_message("INFO", "Memory pool initialized with %d blocks", MEMORY_POOL_SIZE);
    
    /* Fetch configuration from API */
    log_message("INFO", "Fetching configuration from API...");
    char *api_response = fetch_api_data(API_URL);
    if (!api_response) {
        log_message("ERROR", "Failed to fetch API data");
        destroy_memory_pool(&g_memory_pool);
        pthread_mutex_destroy(&g_stats.lock);
        return 1;
    }
    
    /* Parse session configuration */
    if (!parse_session_config(api_response, &session)) {
        log_message("ERROR", "Failed to parse session configuration");
        free(api_response);
        destroy_memory_pool(&g_memory_pool);
        pthread_mutex_destroy(&g_stats.lock);
        return 1;
    }
    free(api_response);
    
    /* Convert payloads from hex to binary */
    convert_payloads(&session);
    
    log_message("INFO", "Configuration loaded:");
    log_message("INFO", "  Target: %s:%d", session.target_ip, session.target_port);
    log_message("INFO", "  Duration: %u seconds", session.duration);
    log_message("INFO", "  Payloads: %zu, %zu, %zu bytes", 
                session.payload_lens[0], 
                session.payload_lens[1], 
                session.payload_lens[2]);
    
    /* Start worker threads */
    log_message("INFO", "Starting %d worker threads with %d sockets each...", 
                num_workers, SOCKETS_PER_THREAD);
    
    if (!start_workers(workers, num_workers, &session)) {
        log_message("ERROR", "Failed to start worker threads");
        destroy_memory_pool(&g_memory_pool);
        pthread_mutex_destroy(&g_stats.lock);
        return 1;
    }
    
    /* Monitor progress */
    time_t start_time = time(NULL);
    time_t last_print = start_time;
    
    while (g_running && (difftime(time(NULL), start_time) < (double)session.duration)) {
        sleep(1);
        
        /* Print stats every 5 seconds */
        if (difftime(time(NULL), last_print) >= 5.0) {
            print_stats();
            last_print = time(NULL);
        }
    }
    
    /* Stop workers */
    log_message("INFO", "Stopping workers...");
    stop_workers(workers, num_workers);
    
    /* Final statistics */
    g_stats.end_time = time(NULL);
    print_stats();
    
    /* Cleanup */
    destroy_memory_pool(&g_memory_pool);
    pthread_mutex_destroy(&g_stats.lock);
    
    log_message("INFO", "Shutdown complete");
    return 0;
}
