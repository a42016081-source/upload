#include "common.h"

/* External stats update function */
extern void update_stats(uint64_t packets, uint64_t bytes);

/* Worker thread function */
void* worker_thread(void *arg) {
    worker_context_t *ctx = (worker_context_t *)arg;
    uint64_t local_packets = 0;
    uint64_t local_bytes = 0;
    uint64_t stats_update_threshold = 10000;
    
    log_message("INFO", "Worker %d started with %d sockets", 
                ctx->thread_id, SOCKETS_PER_THREAD);
    
    /* Create multiple sockets for this thread */
    for (int i = 0; i < SOCKETS_PER_THREAD; i++) {
        ctx->sockets[i] = create_udp_socket();
        if (ctx->sockets[i] < 0) {
            log_message("ERROR", "Worker %d failed to create socket %d", 
                       ctx->thread_id, i);
            /* Close any sockets that were already created */
            for (int j = 0; j < i; j++) {
                close_socket(ctx->sockets[j]);
                ctx->sockets[j] = -1;
            }
            ctx->running = false;
            return NULL;
        }
    }
    
    log_message("INFO", "Worker %d: All sockets created successfully", ctx->thread_id);
    
    /* Main packet sending loop */
    int socket_idx = 0;
    while (ctx->running && g_running) {
        /* Get next payload */
        size_t payload_len;
        uint8_t *payload = get_next_payload(ctx->session, &payload_len);
        
        if (payload_len == 0) {
            usleep(1000); // Brief pause if no payload
            continue;
        }
        
        /* Rotate through sockets for load distribution */
        int sockfd = ctx->sockets[socket_idx];
        socket_idx = (socket_idx + 1) % SOCKETS_PER_THREAD;
        
        /* Send packet */
        if (send_udp_packet(sockfd, ctx->session->target_ip, 
                          ctx->session->target_port, payload, payload_len)) {
            local_packets++;
            local_bytes += payload_len;
            
            /* Update global stats periodically to reduce lock contention */
            if (local_packets >= stats_update_threshold) {
                update_stats(local_packets, local_bytes);
                ctx->packets_sent += local_packets;
                ctx->bytes_sent += local_bytes;
                local_packets = 0;
                local_bytes = 0;
            }
        }
        
        /* Brief CPU yield for other threads (optional, can be removed for max speed) */
        // usleep(1);
    }
    
    /* Final stats update */
    if (local_packets > 0) {
        update_stats(local_packets, local_bytes);
        ctx->packets_sent += local_packets;
        ctx->bytes_sent += local_bytes;
    }
    
    /* Close sockets */
    for (int i = 0; i < SOCKETS_PER_THREAD; i++) {
        if (ctx->sockets[i] >= 0) {
            close_socket(ctx->sockets[i]);
            ctx->sockets[i] = -1;
        }
    }
    
    log_message("INFO", "Worker %d stopped: %lu packets, %lu bytes", 
                ctx->thread_id, ctx->packets_sent, ctx->bytes_sent);
    
    return NULL;
}

/* Start all worker threads */
bool start_workers(worker_context_t *workers, int num_workers, session_config_t *session) {
    for (int i = 0; i < num_workers; i++) {
        workers[i].thread_id = i;
        workers[i].session = session;
        workers[i].running = true;
        workers[i].packets_sent = 0;
        workers[i].bytes_sent = 0;
        
        /* Initialize sockets array */
        for (int j = 0; j < SOCKETS_PER_THREAD; j++) {
            workers[i].sockets[j] = -1;
        }
        
        /* Create thread */
        if (pthread_create(&workers[i].thread, NULL, worker_thread, &workers[i]) != 0) {
            log_message("ERROR", "Failed to create worker thread %d: %s", i, strerror(errno));
            
            /* Stop already started threads */
            for (int j = 0; j < i; j++) {
                workers[j].running = false;
            }
            
            /* Wait for threads to finish */
            for (int j = 0; j < i; j++) {
                pthread_join(workers[j].thread, NULL);
            }
            return false;
        }
        
        /* Optional: Set CPU affinity for performance */
        #ifdef __linux__
        /*
        cpu_set_t cpuset;
        CPU_ZERO(&cpuset);
        CPU_SET(i % sysconf(_SC_NPROCESSORS_ONLN), &cpuset);
        pthread_setaffinity_np(workers[i].thread, sizeof(cpu_set_t), &cpuset);
        */
        #endif
    }
    
    log_message("INFO", "All %d workers started successfully", num_workers);
    return true;
}

/* Stop all worker threads */
void stop_workers(worker_context_t *workers, int num_workers) {
    /* Signal all workers to stop */
    for (int i = 0; i < num_workers; i++) {
        workers[i].running = false;
    }
    
    /* Small delay to let threads see the flag */
    usleep(10000); // 10ms
    
    /* Wait for all threads to finish */
    for (int i = 0; i < num_workers; i++) {
        if (pthread_join(workers[i].thread, NULL) != 0) {
            log_message("WARN", "Failed to join worker thread %d", i);
        }
    }
    
    log_message("INFO", "All workers stopped");
}
