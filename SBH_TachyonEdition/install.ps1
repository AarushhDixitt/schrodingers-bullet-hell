# Installs the newest Tachyon Edition, or updates it, without any windows. In PowerShell:
#   irm https://raw.githubusercontent.com/AarushhDixitt/schrodingers-bullet-hell/main/SBH_TachyonEdition/install.ps1 | iex
# It downloads the launcher from the Releases page and installs it silently, to where it was before, or else to your own
# programs folder, with a shortcut on the desktop and in the Start menu. Then the launcher opens and downloads the game. Progress is kept.
# (This file has plain letters only, because older PowerShells read others wrongly.)
& {
  $ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue' # with the progress bar, old PowerShells download many times slower
  $game = "Schr$([char]0xF6)dinger's Bullet Hell: Tachyon Edition"
  if ($env:OS -ne 'Windows_NT') { Write-Host "$game needs Windows. In a browser: https://aarushhdixitt.github.io/schrodingers-bullet-hell/"; return }
  $setup = Join-Path $env:TEMP 'SBH_TachyonEdition-Launcher.exe'
  try {
    Write-Host "Downloading $game ..."
    $from = 'https://github.com/AarushhDixitt/schrodingers-bullet-hell/releases/latest/download/'
    try { Invoke-WebRequest ($from + 'SBH_TachyonEdition-Launcher.exe') -OutFile $setup -UseBasicParsing }
    catch { Invoke-WebRequest ($from + 'SBH_TachyonEdition-setup.exe') -OutFile $setup -UseBasicParsing } # its name up to 1.2
    Write-Host 'Installing ...'
    $done = Start-Process $setup -ArgumentList '/S' -Wait -PassThru
    if ($done.ExitCode -ne 0) { throw 'The installation could not finish. If the game is open, close it and try again.' }
    $at = (Get-ItemProperty 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\SchrodingersBulletHell.Cpp' -ErrorAction SilentlyContinue).InstallLocation
    if ($at) { Start-Process (Join-Path $at 'SchrodingersBulletHell.exe') -ArgumentList '--get' -WorkingDirectory $at }
    Write-Host 'Done. The launcher is open and gets the game. Later you find it on the desktop or in the Start menu.' -ForegroundColor Green
  } catch { Write-Host "It didn't work: $($_.Exception.Message)" -ForegroundColor Red }
  finally { Remove-Item $setup -ErrorAction SilentlyContinue }
}
