# PartScout: Windows quick start

## Build and run

Install MinGW-w64/MSYS2 UCRT64 and make sure `g++` is available in PowerShell.
Run these commands from the PartScout project folder:

```powershell
g++ -std=c++17 -pthread src\http_server.cpp src\auth.cpp src\admin.cpp src\builds.cpp src\catalogue.cpp src\compatibility.cpp src\planner.cpp src\worker.cpp -lws2_32 -o PartScoutServer.exe
.\PartScoutServer.exe
```

Open <http://127.0.0.1:8080/>. Press **Ctrl+C** to stop the server. Rebuild with
the same `g++` command after changing the C++ source. The server must run from
the project folder so it can find `data\` and `frontend\`.

## Fresh user-data reset

Stop PartScout with **Ctrl+C**. From the project folder, paste this into
64-bit PowerShell. It keeps only the existing `admin` account and clears saved
builds and shares; it creates no backups.

```powershell
$ErrorActionPreference = 'Stop'
if ([IntPtr]::Size -ne 8) { throw 'Use 64-bit PowerShell.' }
if (Get-Process -Name PartScoutServer -ErrorAction SilentlyContinue) {
  throw 'Stop PartScoutServer first.'
}

$dataDir = (Resolve-Path .\data).Path
$usersPath = Join-Path $dataDir 'users.bin'
$reader = [System.IO.BinaryReader]::new([System.IO.File]::OpenRead($usersPath))
try {
  $count = $reader.ReadUInt64()
  if ($count -gt 100000) { throw 'Invalid users.bin; no data was changed.' }
  $adminCount = 0
  for ([UInt64]$i = 0; $i -lt $count; $i++) {
    $length = $reader.ReadUInt64()
    if ($length -gt 1048576 -or $length -gt $reader.BaseStream.Length - $reader.BaseStream.Position) { throw 'Invalid users.bin; no data was changed.' }
    $name = $reader.ReadBytes([int]$length)
    $length = $reader.ReadUInt64()
    if ($length -gt 1048576 -or $length -gt $reader.BaseStream.Length - $reader.BaseStream.Position) { throw 'Invalid users.bin; no data was changed.' }
    $hash = $reader.ReadBytes([int]$length)
    if ([Text.Encoding]::UTF8.GetString($name) -ceq 'admin') { $adminCount++; $adminName = $name; $adminHash = $hash }
  }
  if ($adminCount -ne 1 -or $reader.BaseStream.Position -ne $reader.BaseStream.Length) { throw 'Expected one valid admin record; no data was changed.' }
} finally { $reader.Dispose() }
if ((Read-Host 'Type RESET to continue') -cne 'RESET') { throw 'Reset cancelled; no data was changed.' }

$memory = [System.IO.MemoryStream]::new()
$writer = [System.IO.BinaryWriter]::new($memory)
$writer.Write([UInt64]1); $writer.Write([UInt64]$adminName.Length); $writer.Write([byte[]]$adminName)
$writer.Write([UInt64]$adminHash.Length); $writer.Write([byte[]]$adminHash); $writer.Flush()
$newUsers = $memory.ToArray(); $writer.Dispose(); $memory.Dispose()

$tag = [Guid]::NewGuid().ToString('N')
$buildsPath = Join-Path $dataDir 'builds.bin'; $sharesPath = Join-Path $dataDir 'shares.bin'
$temps = @((Join-Path $dataDir "users.$tag.tmp"), (Join-Path $dataDir "builds.$tag.tmp"), (Join-Path $dataDir "shares.$tag.tmp"))
$usersTemp = $temps[0]; $buildsTemp = $temps[1]; $sharesTemp = $temps[2]
try {
  [IO.File]::WriteAllBytes($usersTemp, $newUsers)
  $empty = [byte[]](0,0,0,0,0,0,0,0)
  [IO.File]::WriteAllBytes($buildsTemp, $empty); [IO.File]::WriteAllBytes($sharesTemp, $empty)
  Move-Item -LiteralPath $usersTemp -Destination $usersPath -Force
  Move-Item -LiteralPath $buildsTemp -Destination $buildsPath -Force
  Move-Item -LiteralPath $sharesTemp -Destination $sharesPath -Force
} finally {
  foreach ($temp in $temps) { if (Test-Path -LiteralPath $temp) { Remove-Item -LiteralPath $temp -Force } }
}
```

This leaves the seeded catalogue, offers, prices, configuration, and password
list unchanged. It stops without changing files if `admin` is missing or the
users file is invalid. Restart with `.\PartScoutServer.exe`.

## Docker Deployment & Evaluation

Build and run the Linux container from the project folder:

```sh
docker build -t partscout:eval .
docker run --rm --name partscout-eval -p 8080:8080 \
  -e PORT=8080 -v partscout-data:/app/data partscout:eval
```

Open <http://127.0.0.1:8080/>. The health check is <http://127.0.0.1:8080/health>.
At startup, missing `.bin` files are copied from the image seeds; existing files
are left unchanged. Free-tier container filesystems may reset on restart or
redeploy, which can restore seed state unless the platform provides persistent
storage.

Evaluation account labels: `affan`, `affan2`, and admin `admin`. The local
account database and passwords are intentionally excluded from Git and Docker.
To create the admin account on a fresh install, set `PARTSCOUT_ADMIN_PASSWORD`;
the server creates it at startup if it is missing (the username is `admin`, or
`PARTSCOUT_ADMIN_USERNAME`). An existing account keeps its password. Without an
admin record, the backend disables admin endpoints.
