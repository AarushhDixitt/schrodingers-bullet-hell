# Installs the newest Tachyon Edition, or updates it, without any windows. In PowerShell:
#   irm https://raw.githubusercontent.com/AarushhDixitt/schrodingers-bullet-hell/main/SBH_TachyonEdition/install.ps1 | iex
# It downloads the installer from the Releases page and runs it silently: the game goes to where it was before, or else to
# your own programs folder, with a shortcut on the desktop and in the Start menu. Progress is kept.
# (This file has plain letters only, because older PowerShells read others wrongly.)
& {
  $ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue' # with the progress bar, old PowerShells download many times slower
  $game = "Schr$([char]0xF6)dinger's Bullet Hell: Tachyon Edition"
  if ($env:OS -ne 'Windows_NT') { Write-Host "$game needs Windows. In a browser: https://aarushhdixitt.github.io/schrodingers-bullet-hell/"; return }
  $setup = Join-Path $env:TEMP 'SBH_TachyonEdition-setup.exe'
  try {
    Write-Host "Downloading $game (10 MB) ..."
    Invoke-WebRequest 'https://github.com/AarushhDixitt/schrodingers-bullet-hell/releases/latest/download/SBH_TachyonEdition-setup.exe' -OutFile $setup -UseBasicParsing
    Write-Host 'Installing ...'
    $done = Start-Process $setup -ArgumentList '/S' -Wait -PassThru
    if ($done.ExitCode -ne 0) { throw 'The installer could not finish. If the game is open, close it and try again.' }
    Write-Host 'Done. Start it from the desktop or the Start menu.' -ForegroundColor Green
  } catch { Write-Host "It didn't work: $($_.Exception.Message)" -ForegroundColor Red }
  finally { Remove-Item $setup -ErrorAction SilentlyContinue }
}
