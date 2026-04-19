#!/bin/bash
echo "=== Frontend API (used by Signal SDK) ==="
curl -s -H 'Authorization: default:development.frontend-secret-token' \
    "http://localhost:4242/api/frontend" | python3 -m json.tool
echo ""
echo "=== Client API ==="
curl -s -H 'Authorization: default:development.client-secret-token' \
    "http://localhost:4242/api/client/features" | python3 -m json.tool | head -60
