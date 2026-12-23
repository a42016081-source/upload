#include "common.h"

/* Convert single hex character to value */
static uint8_t hex_char_to_value(char c) {
    if (c >= '0' && c <= '9') return (uint8_t)(c - '0');
    if (c >= 'a' && c <= 'f') return (uint8_t)(c - 'a' + 10);
    if (c >= 'A' && c <= 'F') return (uint8_t)(c - 'A' + 10);
    return 0;
}

/* Convert hex string to binary data */
bool hex_to_binary(const char *hex, uint8_t *binary, size_t *bin_len) {
    size_t hex_len = strlen(hex);
    
    /* Hex string must have even length */
    if (hex_len % 2 != 0) {
        log_message("ERROR", "Hex string has odd length: %zu", hex_len);
        return false;
    }
    
    *bin_len = hex_len / 2;
    
    if (*bin_len > MAX_PAYLOAD_SIZE) {
        log_message("ERROR", "Payload too large: %zu bytes (max: %d)", 
                    *bin_len, MAX_PAYLOAD_SIZE);
        return false;
    }
    
    for (size_t i = 0; i < *bin_len; i++) {
        binary[i] = (uint8_t)((hex_char_to_value(hex[i * 2]) << 4) | 
                              hex_char_to_value(hex[i * 2 + 1]));
    }
    
    return true;
}

/* Convert all payloads from hex to binary */
void convert_payloads(session_config_t *config) {
    for (int i = 0; i < MAX_PAYLOADS; i++) {
        if (strlen(config->payloads[i]) > 0) {
            if (hex_to_binary(config->payloads[i], 
                            config->payload_bins[i], 
                            &config->payload_lens[i])) {
                log_message("INFO", "Payload %d converted: %zu bytes", 
                           i + 1, config->payload_lens[i]);
            } else {
                log_message("ERROR", "Failed to convert payload %d", i + 1);
                /* Use default payload */
                const char *default_hex = "48656c6c6f576f726c64"; // "HelloWorld"
                hex_to_binary(default_hex, config->payload_bins[i], 
                            &config->payload_lens[i]);
            }
        } else {
            /* Empty payload, use default */
            const char *default_hex = "48656c6c6f"; // "Hello"
            hex_to_binary(default_hex, config->payload_bins[i], 
                        &config->payload_lens[i]);
            log_message("WARN", "Payload %d empty, using default", i + 1);
        }
    }
}

/* Get next payload with rotation (thread-safe using thread-local counter) */
uint8_t* get_next_payload(session_config_t *config, size_t *len) {
    static __thread uint32_t counter = 0;
    size_t idx = (size_t)(counter % (uint32_t)MAX_PAYLOADS);
    counter++;
    
    *len = config->payload_lens[idx];
    return config->payload_bins[idx];
}
