#!/bin/bash
# SPDX-FileCopyrightText: Copyright 2025 Vector Informatik GmbH
# SPDX-License-Identifier: MIT

PORT="${1:-1234}" # Default port: 1234
CLIENT_PORT="$2" # Optional: only accept clients connecting from this source port

if [ -n "$CLIENT_PORT" ]; then
  echo "[info] TCP server awaiting connection on port $PORT from client port $CLIENT_PORT..."
  SOURCEPORT_OPT=",sourceport=$CLIENT_PORT"
else
  echo "[info] TCP server awaiting connection on port $PORT..."
fi
echo "[info] Press CTRL + C to stop the process..."

# exec: socat replaces this shell, so killing the script also stops socat
exec socat -v TCP4-LISTEN:"$PORT",reuseaddr,fork"$SOURCEPORT_OPT" SYSTEM:"cat"
