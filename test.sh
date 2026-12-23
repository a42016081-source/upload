#!/bin/bash
# Test script for UDP Traffic Generator
# Creates a test configuration file for demonstration

cat > test_config.json << 'EOF'
{
  "active_sessions": 1,
  "sessions": [
    {
      "ip": "127.0.0.1",
      "port": "9999",
      "time": "10",
      "payload1": "48656c6c6f20576f726c6421",
      "payload2": "5465737420506179",
      "payload3": "44617461"
    }
  ]
}
EOF

echo "Test configuration created: test_config.json"
echo ""
echo "To test the parser, you can modify main.c to read from this file"
echo "or use a local HTTP server to serve this JSON."
echo ""
echo "Example test with netcat (in another terminal):"
echo "  nc -ul 9999"
echo ""
echo "Then run: ./udp_traffic_gen"
