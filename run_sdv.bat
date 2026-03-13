@ECHO OFF
SET BUILD_DIR=/mnt/c/Users/swarc/Documents/Programming/cursor/sdv-feature-flag-platform/build
SET CONF_DIR=/mnt/c/Users/swarc/Documents/Programming/cursor/sdv-feature-flag-platform

ECHO Cleaning up previous processes...
wsl -d Ubuntu -u root -- bash -c "pkill -f SdvPlatform; pkill -f EventBusHost; pkill -f Watchdog" 2>NUL
TIMEOUT /T 2 /NOBREAK > NUL

START "SDV Feature Flag Platform" /NORMAL wsl -d Ubuntu -u root -- bash -c "cd %BUILD_DIR% && ./SdvPlatform %CONF_DIR%/config/SdvPlatform.conf"
