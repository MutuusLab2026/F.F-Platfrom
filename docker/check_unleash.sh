#!/bin/bash
for f in NavigationFeature AdasFeature EvEnergyFeature; do
    echo "=== $f ==="
    curl -s -H 'Authorization: *:*.admin-secret-token' \
        "http://localhost:4242/api/admin/projects/default/features/$f" \
        | python3 -c 'import sys,json; d=json.load(sys.stdin); [print("  " + e["name"] + ": enabled=" + str(e["enabled"])) for e in d.get("environments",[])]'
done
