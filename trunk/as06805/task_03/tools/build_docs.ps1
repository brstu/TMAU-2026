# Builds Doxygen HTML documentation for task_03.
#
# Doxygen 1.17 on Windows cannot write HTML files into a directory whose
# absolute path contains non-ASCII characters (it fails on doxygen_crawl.html).
# If the project path contains such characters, the project is exposed through
# a temporary directory junction with an ASCII path and Doxygen is started
# from there. The generated files still land in <project>\doc\html.

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $PSScriptRoot
Push-Location $root
try {
    if (-not (Get-Command doxygen -ErrorAction SilentlyContinue)) {
        throw "doxygen was not found in PATH"
    }

    $link = Join-Path $env:TEMP "as06805_task_03_docs_link"
    $useLink = $false

    if ($root -match '[^\x00-\x7F]') {
        if (Test-Path $link) {
            (Get-Item $link).Delete()
        }
        New-Item -ItemType Junction -Path $link -Target $root | Out-Null
        $useLink = $true
        Set-Location $link
    }

    try {
        & doxygen Doxyfile
        if ($LASTEXITCODE -ne 0) {
            throw "doxygen failed with exit code $LASTEXITCODE"
        }
    }
    finally {
        Set-Location $root
        if ($useLink -and (Test-Path $link)) {
            (Get-Item $link).Delete()
        }
    }

    $html = Join-Path $root "doc\html"
    if (-not (Test-Path (Join-Path $html "index.html"))) {
        throw "doc\html\index.html was not created"
    }

    # GitHub Pages must not run Jekyll over the generated HTML.
    New-Item -ItemType File -Force -Path (Join-Path $html ".nojekyll") | Out-Null
    Write-Host "Doxygen documentation: $html\index.html"
}
finally {
    Pop-Location
}
