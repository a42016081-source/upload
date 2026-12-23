#include "common.h"
#include <stdarg.h>

/* HTTP response buffer */
typedef struct {
    char *data;
    size_t size;
} http_response_t;

/* Callback for libcurl to write response data */
static size_t write_callback(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t realsize = size * nmemb;
    http_response_t *mem = (http_response_t *)userp;
    
    char *ptr = realloc(mem->data, mem->size + realsize + 1);
    if (!ptr) {
        log_message("ERROR", "Failed to allocate memory for HTTP response");
        return 0;
    }
    
    mem->data = ptr;
    memcpy(&(mem->data[mem->size]), contents, realsize);
    mem->size += realsize;
    mem->data[mem->size] = 0;
    
    return realsize;
}

/* Fetch data from API */
char* fetch_api_data(const char *url) {
    CURL *curl;
    CURLcode res;
    http_response_t response = {0};
    
    response.data = malloc(1);
    if (!response.data) {
        log_message("ERROR", "Failed to allocate initial memory");
        return NULL;
    }
    response.size = 0;
    
    curl_global_init(CURL_GLOBAL_DEFAULT);
    curl = curl_easy_init();
    
    if (!curl) {
        log_message("ERROR", "Failed to initialize CURL");
        free(response.data);
        curl_global_cleanup();
        return NULL;
    }
    
    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&response);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "udp-traffic-generator/1.0");
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L); // For self-signed certs
    
    res = curl_easy_perform(curl);
    
    if (res != CURLE_OK) {
        log_message("ERROR", "CURL request failed: %s", curl_easy_strerror(res));
        free(response.data);
        curl_easy_cleanup(curl);
        curl_global_cleanup();
        return NULL;
    }
    
    long http_code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
    
    if (http_code != 200) {
        log_message("ERROR", "HTTP request returned code %ld", http_code);
        free(response.data);
        curl_easy_cleanup(curl);
        curl_global_cleanup();
        return NULL;
    }
    
    curl_easy_cleanup(curl);
    curl_global_cleanup();
    
    log_message("INFO", "API response received (%zu bytes)", response.size);
    return response.data;
}

/* Parse session configuration from JSON */
bool parse_session_config(const char *json_str, session_config_t *config) {
    struct json_object *parsed_json;
    struct json_object *sessions_array;
    struct json_object *session_obj, *ip_obj, *port_obj, *time_obj;
    struct json_object *payload1_obj, *payload2_obj, *payload3_obj;
    
    parsed_json = json_tokener_parse(json_str);
    if (!parsed_json) {
        log_message("ERROR", "Failed to parse JSON");
        return false;
    }
    
    /* Check for sessions array format */
    if (json_object_object_get_ex(parsed_json, "sessions", &sessions_array)) {
        /* New format: {"active_sessions": N, "sessions": [...]} */
        
        if (!json_object_is_type(sessions_array, json_type_array)) {
            log_message("ERROR", "'sessions' is not an array");
            json_object_put(parsed_json);
            return false;
        }
        
        size_t array_len = (size_t)json_object_array_length(sessions_array);
        log_message("INFO", "Found %zu sessions in API response", array_len);
        
        if (array_len == 0) {
            log_message("ERROR", "No active sessions available");
            json_object_put(parsed_json);
            return false;
        }
        
        /* Get first session */
        session_obj = json_object_array_get_idx(sessions_array, 0);
        if (!session_obj) {
            log_message("ERROR", "Failed to get first session");
            json_object_put(parsed_json);
            return false;
        }
        
    } else {
        /* Old format: direct object with ip, port, time, etc. */
        session_obj = parsed_json;
    }
    
    /* Extract IP */
    if (!json_object_object_get_ex(session_obj, "ip", &ip_obj)) {
        log_message("ERROR", "Missing 'ip' field in session");
        json_object_put(parsed_json);
        return false;
    }
    strncpy(config->target_ip, json_object_get_string(ip_obj), sizeof(config->target_ip) - 1);
    config->target_ip[sizeof(config->target_ip) - 1] = '\0'; // Ensure null termination
    
    /* Extract port */
    if (!json_object_object_get_ex(session_obj, "port", &port_obj)) {
        log_message("ERROR", "Missing 'port' field in session");
        json_object_put(parsed_json);
        return false;
    }
    
    /* Handle port as string or int */
    if (json_object_is_type(port_obj, json_type_string)) {
        config->target_port = (uint16_t)atoi(json_object_get_string(port_obj));
    } else {
        config->target_port = (uint16_t)json_object_get_int(port_obj);
    }
    
    /* Extract time (duration) */
    if (!json_object_object_get_ex(session_obj, "time", &time_obj)) {
        log_message("ERROR", "Missing 'time' field in session");
        json_object_put(parsed_json);
        return false;
    }
    
    /* Handle time as string or int */
    if (json_object_is_type(time_obj, json_type_string)) {
        config->duration = (uint32_t)atoi(json_object_get_string(time_obj));
    } else {
        config->duration = (uint32_t)json_object_get_int(time_obj);
    }
    
    /* Extract payloads */
    if (json_object_object_get_ex(session_obj, "payload1", &payload1_obj)) {
        strncpy(config->payloads[0], json_object_get_string(payload1_obj), 
                sizeof(config->payloads[0]) - 1);
        config->payloads[0][sizeof(config->payloads[0]) - 1] = '\0';
    } else if (json_object_object_get_ex(session_obj, "method", &payload1_obj)) {
        strncpy(config->payloads[0], json_object_get_string(payload1_obj), 
                sizeof(config->payloads[0]) - 1);
        config->payloads[0][sizeof(config->payloads[0]) - 1] = '\0';
    } else {
        log_message("WARN", "No payload1 found, using default");
        strncpy(config->payloads[0], "48656c6c6f576f726c64", sizeof(config->payloads[0]) - 1);
        config->payloads[0][sizeof(config->payloads[0]) - 1] = '\0';
    }
    
    if (json_object_object_get_ex(session_obj, "payload2", &payload2_obj)) {
        strncpy(config->payloads[1], json_object_get_string(payload2_obj), 
                sizeof(config->payloads[1]) - 1);
        config->payloads[1][sizeof(config->payloads[1]) - 1] = '\0';
    } else {
        /* Copy from payload 0 with bounds checking */
        size_t len = strlen(config->payloads[0]);
        if (len >= sizeof(config->payloads[1])) {
            len = sizeof(config->payloads[1]) - 1;
        }
        memcpy(config->payloads[1], config->payloads[0], len);
        config->payloads[1][len] = '\0';
    }
    
    if (json_object_object_get_ex(session_obj, "payload3", &payload3_obj)) {
        strncpy(config->payloads[2], json_object_get_string(payload3_obj), 
                sizeof(config->payloads[2]) - 1);
        config->payloads[2][sizeof(config->payloads[2]) - 1] = '\0';
    } else {
        /* Copy from payload 0 with bounds checking */
        size_t len = strlen(config->payloads[0]);
        if (len >= sizeof(config->payloads[2])) {
            len = sizeof(config->payloads[2]) - 1;
        }
        memcpy(config->payloads[2], config->payloads[0], len);
        config->payloads[2][len] = '\0';
    }
    
    config->active = true;
    
    json_object_put(parsed_json);
    return true;
}

/* Logging function with timestamp */
void log_message(const char *level, const char *format, ...) {
    time_t now;
    struct tm *timeinfo;
    char timestamp[32];
    
    time(&now);
    timeinfo = localtime(&now);
    if (timeinfo) {
        strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", timeinfo);
        printf("[%s] [%s] ", timestamp, level);
    } else {
        printf("[ERROR] [%s] ", level);
    }
    
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    
    printf("\n");
    fflush(stdout);
}

/* Calculate time difference in seconds */
double get_time_diff(struct timeval *start, struct timeval *end) {
    return (double)(end->tv_sec - start->tv_sec) + 
           (double)(end->tv_usec - start->tv_usec) / 1000000.0;
}
