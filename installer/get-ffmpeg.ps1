param([Parameter(Mandatory=$true)][string]$Dest)
# Telecharge ffmpeg (build "essentials") et copie ffmpeg.exe dans le dossier d'installation.
$ErrorActionPreference = 'Stop'
try {
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    $zip = Join-Path $env:TEMP 'promedia-ffmpeg.zip'
    $dir = Join-Path $env:TEMP 'promedia-ffmpeg'
    Invoke-WebRequest -Uri 'https://www.gyan.dev/ffmpeg/builds/ffmpeg-release-essentials.zip' -OutFile $zip -UseBasicParsing
    if (Test-Path $dir) { Remove-Item $dir -Recurse -Force }
    Expand-Archive -Path $zip -DestinationPath $dir -Force
    $exe = Get-ChildItem -Path $dir -Recurse -Filter ffmpeg.exe | Select-Object -First 1
    Copy-Item -Path $exe.FullName -Destination (Join-Path $Dest 'ffmpeg.exe') -Force
    Remove-Item $zip -Force -ErrorAction SilentlyContinue
    Remove-Item $dir -Recurse -Force -ErrorAction SilentlyContinue
} catch {
    # Pas bloquant : l'utilisateur pourra placer ffmpeg.exe a cote du programme.
    exit 0
}
