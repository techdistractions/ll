param([Parameter(Mandatory=$true)][string]$BindIP,[int]$Port=7979)
$ErrorActionPreference='Stop'
$listener=New-Object System.Net.Sockets.TcpListener ([Net.IPAddress]::Parse($BindIP)), $Port
$listener.Start()
try {
    Write-Host "Private-LAN test listener on ${BindIP}:$Port (Ctrl+C to stop)"
    while ($true) {
        $client=$listener.AcceptTcpClient()
        try {
            $client.ReceiveTimeout=10000
            $stream=$client.GetStream()
            $q=New-Object System.Text.StringBuilder
            for($i=0;$i -lt 256;$i++) { $b=$stream.ReadByte(); if($b -lt 0 -or $b -eq 10){break}; if($b -ne 13){[void]$q.Append([char]$b)} }
            $first=[Text.Encoding]::ASCII.GetBytes("START`r`n"+('A'*300)+"`r`n")
            $stream.Write($first,0,$first.Length)
            Start-Sleep -Seconds 3
            $tail=[Text.Encoding]::ASCII.GetBytes("TAIL-OK`r`n")
            $stream.Write($tail,0,$tail.Length)
            $client.Client.Shutdown([Net.Sockets.SocketShutdown]::Send)
            Write-Host "Sent delayed tail and closed; query: $q"
        } finally { $client.Close() }
    }
} finally { $listener.Stop() }
