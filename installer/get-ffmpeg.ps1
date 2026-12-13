param([Parameter(Mandatory=$true)][string]$Dest)
# Telecharge ffmpeg (build "essentials"), VERIFIE son empreinte SHA-256, puis copie ffmpeg.exe
# dans le dossier d'installation. Si quelque chose ne va pas, rien n'est installe (non bloquant).
$ErrorActionPreference = 'Stop'
$zip = Join-Path $env:TEMP 'promedia-ffmpeg.zip'
$dir = Join-Path $env:TEMP 'promedia-ffmpeg'
try {
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    $base = 'https://www.gyan.dev/ffmpeg/builds/ffmpeg-release-essentials.zip'

    # 1) empreinte officielle publiee par l'auteur du build
    $content = (Invoke-WebRequest -Uri ($base + '.sha256') -UseBasicParsing).Content
    if ($content -is [byte[]]) { $content = [System.Text.Encoding]::UTF8.GetString($content) }
    $expected = ($content.Trim() -split '\s+')[0].ToLower()
    if ($expected.Length -ne 64) { throw 'empreinte illisible' }

    # 2) telechargement + comparaison
    Invoke-WebRequest -Uri $base -OutFile $zip -UseBasicParsing
    $actual = (Get-FileHash -Path $zip -Algorithm SHA256).Hash.ToLower()
    if ($actual -ne $expected) { throw 'empreinte differente : fichier refuse' }

    # 3) extraction de ffmpeg.exe uniquement
    if (Test-Path $dir) { Remove-Item $dir -Recurse -Force }
    Expand-Archive -Path $zip -DestinationPath $dir -Force
    $exe = Get-ChildItem -Path $dir -Recurse -Filter ffmpeg.exe | Select-Object -First 1
    Copy-Item -Path $exe.FullName -Destination (Join-Path $Dest 'ffmpeg.exe') -Force
} catch {
    # Pas bloquant : l'utilisateur pourra placer ffmpeg.exe a cote du programme.
} finally {
    Remove-Item $zip -Force -ErrorAction SilentlyContinue
    Remove-Item $dir -Recurse -Force -ErrorAction SilentlyContinue
}
exit 0
