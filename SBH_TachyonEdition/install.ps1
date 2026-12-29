# Installs the newest Tachyon Edition, or updates it, without any windows. In PowerShell:
#   irm https://raw.githubusercontent.com/AarushhDixitt/schrodingers-bullet-hell/main/SBH_TachyonEdition/install.ps1 | iex
# It downloads the installer from the Releases page and runs it silently. That gets the launcher and the game, to where they were
# before, or else to your own programs folder, with a shortcut on the desktop and in the Start menu. Progress is kept.
# (This file has plain letters only, because older PowerShells read others wrongly.)
& {
  $ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue' # with the progress bar, old PowerShells download many times slower
  $game = "Schr$([char]0xF6)dinger's Bullet Hell: Tachyon Edition"
  if ($env:OS -ne 'Windows_NT') { Write-Host "$game needs Windows. In a browser: https://aarushhdixitt.github.io/schrodingers-bullet-hell/"; return }
  $setup = Join-Path $env:TEMP 'SBH_TachyonEdition-Installer.exe'
  try {
    Write-Host "Downloading $game ..."
    $from = 'https://github.com/AarushhDixitt/schrodingers-bullet-hell/releases/latest/download/'
    try { Invoke-WebRequest ($from + 'SBH_TachyonEdition-Installer.exe') -OutFile $setup -UseBasicParsing }
    catch { Invoke-WebRequest ($from + 'SBH_TachyonEdition-Launcher.exe') -OutFile $setup -UseBasicParsing } # its name up to 1.7
    Write-Host 'Installing: this downloads the launcher and the game (14 MB) ...'
    $done = Start-Process $setup -ArgumentList '/S' -Wait -PassThru
    if ($done.ExitCode -ne 0) { throw 'The installation could not finish. Check your internet connection, close the game if it is open, and try again.' }
    Write-Host 'Done. Open it from the desktop or the Start menu.' -ForegroundColor Green
  } catch { Write-Host "It didn't work: $($_.Exception.Message)" -ForegroundColor Red }
  finally { Remove-Item $setup -ErrorAction SilentlyContinue }
}
