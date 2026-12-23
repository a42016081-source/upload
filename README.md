# UDP Traffic Generator

High-performance C-based UDP traffic generator that fetches session configuration from an API and sends optimized UDP traffic using raw sockets and multi-threading.

## Features

- **API Integration**: Automatically fetches configuration (IP, port, duration, payloads) from remote API
- **High Performance**: Multi-threaded architecture with socket pooling
- **Optimized Networking**: Raw UDP sockets with non-blocking I/O and socket reuse
- **Memory Efficiency**: Custom memory pool for buffer reuse
- **Payload Management**: Supports 3 hex payloads with automatic rotation
- **Real-time Monitoring**: Live statistics tracking (packets/sec, throughput, duration)
- **Graceful Shutdown**: Handles CTRL+C and SIGTERM signals properly

## Architecture

### Components

- **main.c**: Entry point, orchestration, statistics
- **utils.c**: API fetching (libcurl), JSON parsing (json-c), logging
- **payload.c**: Hex to binary conversion, payload rotation
- **memory.c**: Memory pool management for buffer reuse
- **socket.c**: UDP socket creation, packet sending, socket optimization
- **thread.c**: Thread pool, worker threads, socket pooling
- **common.h**: Shared definitions, structures, constants

### Performance Optimizations

1. **Multi-threading**: 16 worker threads by default
2. **Socket Pooling**: 4 sockets per thread (64 total)
3. **Memory Pooling**: Pre-allocated buffer pool (1024 blocks)
4. **Non-blocking I/O**: Prevents thread blocking on socket operations
5. **Socket Reuse**: SO_REUSEADDR and SO_REUSEPORT enabled
6. **Batch Statistics**: Periodic stats updates to reduce lock contention
7. **Thread-local Payload Counter**: Eliminates synchronization overhead

## Requirements

### System Dependencies

```bash
sudo apt-get update
sudo apt-get install -y build-essential libcurl4-openssl-dev libjson-c-dev
```

### Libraries Used

- **pthread**: Multi-threading support (standard)
- **libcurl**: HTTP API requests
- **json-c**: JSON parsing
- **Standard C library**: Socket operations, memory management

## Compilation

### Standard Build

```bash
make
```

This creates the `udp_traffic_gen` executable with full optimizations (-O3 -march=native).

### Debug Build

```bash
make debug
```

Includes debug symbols for troubleshooting.

### Clean Build Files

```bash
make clean
```

## Usage

### Basic Execution

```bash
./udp_traffic_gen
```

The program will:
1. Fetch configuration from the API
2. Parse target IP, port, duration, and payloads
3. Start worker threads with socket pools
4. Send UDP traffic for the specified duration
5. Display statistics every 5 seconds
6. Exit gracefully after completion

### Interrupt Execution

Press `CTRL+C` to stop the program gracefully. All threads will shut down cleanly and final statistics will be displayed.

### Expected Output

```
[2025-05-12 17:30:00] [INFO] UDP Traffic Generator Starting...
[2025-05-12 17:30:00] [INFO] Memory pool initialized with 1024 blocks
[2025-05-12 17:30:00] [INFO] Fetching configuration from API...
[2025-05-12 17:30:01] [INFO] API response received (256 bytes)
[2025-05-12 17:30:01] [INFO] Payload 1 converted: 64 bytes
[2025-05-12 17:30:01] [INFO] Payload 2 converted: 128 bytes
[2025-05-12 17:30:01] [INFO] Payload 3 converted: 256 bytes
[2025-05-12 17:30:01] [INFO] Configuration loaded:
[2025-05-12 17:30:01] [INFO]   Target: 192.168.1.100:80
[2025-05-12 17:30:01] [INFO]   Duration: 60 seconds
[2025-05-12 17:30:01] [INFO]   Payloads: 64, 128, 256 bytes
[2025-05-12 17:30:01] [INFO] Starting 16 worker threads with 4 sockets each...
[2025-05-12 17:30:01] [INFO] Worker 0 started with 4 sockets
...
[2025-05-12 17:30:01] [INFO] All 16 workers started successfully

=== Statistics ===
Duration: 5 seconds
Total Packets: 1234567
Total Bytes: 123456789 (117.73 MB)
Packets/sec: 246913.40
Throughput: 23.55 MB/s
==================
```

## Configuration

### Modifying Constants (common.h)

```c
#define MAX_THREADS 16              // Number of worker threads
#define SOCKETS_PER_THREAD 4        // Sockets per thread
#define MEMORY_POOL_SIZE 1024       // Memory pool blocks
#define BUFFER_SIZE 2048            // Buffer size per block
#define MAX_PAYLOAD_SIZE 1500       // Maximum payload size
```

### API Configuration

The API URL is defined in `common.h`:
```c
#define API_URL "https://soul-ddos-domain.shop/api/soul?keys=soulcrack-tg-pvt-key"
```

### Expected API Response Format

```json
{
  "ip": "192.168.1.100",
  "port": 80,
  "time": 60,
  "payload1": "48656c6c6f576f726c64",
  "payload2": "54657374506179",
  "payload3": "4461746150616"
}
```

**Fields:**
- `ip`: Target IP address (string)
- `port`: Target port number (integer)
- `time`: Duration in seconds (integer)
- `payload1`, `payload2`, `payload3`: Hex-encoded payloads (strings)

## Performance Tuning

### Increase Thread Count

Edit `common.h` and change:
```c
#define MAX_THREADS 32  // Increase from 16 to 32
```

### Increase Sockets Per Thread

```c
#define SOCKETS_PER_THREAD 8  // Increase from 4 to 8
```

### Adjust Send Rate

In `thread.c`, uncomment the usleep line to limit packet rate:
```c
usleep(1);  // 1 microsecond delay between packets
```

## Troubleshooting

### Compilation Errors

**Error**: `curl/curl.h: No such file or directory`
```bash
sudo apt-get install libcurl4-openssl-dev
```

**Error**: `json-c/json.h: No such file or directory`
```bash
sudo apt-get install libjson-c-dev
```

### Runtime Errors

**Error**: "Failed to create socket"
- Check if you have sufficient file descriptor limits
- Run: `ulimit -n 10000` to increase limit

**Error**: "Failed to fetch API data"
- Verify API URL is accessible
- Check internet connectivity
- Verify API endpoint is responding

**Error**: "Permission denied (publickey)"
- Ensure SSH key has correct permissions: `chmod 600 fuddi.pem`

## Memory Leak Detection

```bash
make clean
make debug
valgrind --leak-check=full ./udp_traffic_gen
```

## Security Considerations

⚠️ **WARNING**: This tool generates network traffic and should only be used:
- On networks you own or have explicit permission to test
- For legitimate testing purposes
- In compliance with local laws and regulations

**Never use this tool for:**
- Unauthorized network attacks
- DDoS attacks
- Any malicious purposes

## File Structure

```
/home/ubuntu/c_file/
├── common.h          # Common definitions and structures
├── main.c            # Entry point and orchestration
├── utils.c           # API fetching, JSON parsing, logging
├── payload.c         # Payload conversion and rotation
├── memory.c          # Memory pool management
├── socket.c          # Socket operations
├── thread.c          # Thread pool and workers
├── Makefile          # Build configuration
└── README.md         # This file
```

## Technical Details

### Socket Options

- `SO_REUSEADDR`: Allow socket reuse
- `SO_REUSEPORT`: Enable port sharing across sockets
- `SO_SNDBUF`: Set send buffer to 1MB
- `O_NONBLOCK`: Non-blocking I/O mode

### Thread Safety

- Global statistics protected by mutex
- Memory pool uses locking for allocation/release
- Payload rotation uses thread-local counters (lock-free)
- Workers operate independently without shared state

## License

This software is provided as-is for educational and testing purposes.

## Author

Created for high-performance UDP traffic generation and testing.

## Version

1.0.0 - Initial release
