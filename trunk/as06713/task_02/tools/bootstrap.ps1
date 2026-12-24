param(
    [Parameter(Mandatory=$true)]
    [ValidateSet('kit.tar.gz','python.tar.gz')]
    [string]$Name,
    [Parameter(Mandatory=$true)]
    [string]$Destination
)
$ErrorActionPreference = 'Stop'
$checksums = @{
    'kit.tar.gz' = 'bcf194fc296ae25647d1f28b8c63bd412ee5b8e4ac673d8d27a86bdd7d276c72'
    'python.tar.gz' = '463a365a96884f4fb40ec4412c1c64c05d8621a32bedee500a5ddf5b1df278c4'
}
try {
    if (-not (Test-Path -LiteralPath $Destination)) {
        [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
        $url = "https://github.com/ssashkll/TMAU-2026/releases/download/lab02-variant20/$Name"
        $partial = "$Destination.partial"
        $client = New-Object Net.WebClient
        try {
            Write-Host "Downloading $Name from the laboratory release..."
            $client.DownloadFile($url, $partial)
        } finally {
            $client.Dispose()
        }
        if ((Get-FileHash -LiteralPath $partial -Algorithm SHA256).Hash -ne $checksums[$Name]) {
            throw 'The downloaded file does not match the recorded SHA-256.'
        }
        Move-Item -LiteralPath $partial -Destination $Destination -Force
    }
    if ((Get-FileHash -LiteralPath $Destination -Algorithm SHA256).Hash -ne $checksums[$Name]) {
        throw 'Archive checksum mismatch.'
    }
} catch {
    Write-Error ("Cannot prepare tools. Internet is required for the first source-only run. " +
        "Alternatively put both release dependency archives into the tools folder for offline use. " +
        $_.Exception.Message)
    exit 1
}
