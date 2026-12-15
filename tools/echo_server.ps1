# SPDX-FileCopyrightText: Copyright 2025 Vector Informatik GmbH
# SPDX-License-Identifier: MIT

param (
  [int]$Port  # Listening port, waiting for a TCP socket connection
    = 1234, # Default value if none is provided
  [int]$ClientPort  # Optional: only accept a client connecting from this source port
    = 0 # Default value: accept any source port
)

# Creating the TCP Listener
$listener = [System.Net.Sockets.TcpListener]::new([System.Net.IPAddress]::Any, $Port)
$listener.Start()
if ($ClientPort -ne 0) {
  Write-Host "[info] TCP server awaiting connection on port $Port from client port $ClientPort..."
} else {
  Write-Host "[info] TCP server awaiting connection on port $Port..."
}

try
{
  # Accept a single client, rejecting those from an unexpected source port
  while ( $true ) {
    $client = $listener.AcceptTcpClient()
    $remotePort = $client.Client.RemoteEndPoint.Port
    if ($ClientPort -eq 0 -or $remotePort -eq $ClientPort) {
      break
    }
    Write-Host "[warn] Rejecting connection from client port $remotePort, expected $ClientPort."
    $client.Close()
  }
  Write-Host "[info] Connection established from client port $remotePort."
  $listener.Stop()

  # Manifest the data streams
  $stream = $client.GetStream()
  try
  {
    $buffer = New-Object byte[] 1024 # Default buffer size
    $encoding = [System.Text.Encoding]::UTF8

    # Read from socket and echo back
    while ( $true ) {
      $bytesRead = $stream.Read($buffer, 0, $buffer.Length)
      if ($bytesRead -eq 0) {
        Write-Host "[info] Client disconnected."
        break
      }

      $receivedData = $encoding.GetString($buffer, 0, $bytesRead)
      Write-Host "[info] Reading $bytesRead bytes: $receivedData"
        
      # Echo back the data
      Write-Host "[info] Writing $bytesRead bytes: $receivedData"
      $stream.Write($buffer, 0, $bytesRead)
      $stream.Flush()
    }
  } finally {
    $stream.Close()
  }
} finally {
  $client.Close()
}
Write-Host "[info] Connection closed."