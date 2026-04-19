@echo off
chcp 65001 >nul
title SDV Feature Flag Platform - Shutdown

echo ==========================================
echo  SDV Feature Flag Platform - Shutdown
echo ==========================================
echo.

echo [1/2] WSL SdvPlatform 종료...
wsl -d Ubuntu -u root -- bash -c "pkill -f SdvPlatform 2>/dev/null && echo '  프로세스 종료됨' || echo '  실행 중인 프로세스 없음'"
echo.

echo [2/2] Docker 컨테이너 종료...
docker compose -f "%~dp0docker\docker-compose.yml" down
echo.

echo ==========================================
echo  All Systems Stopped.
echo ==========================================
timeout /t 2 /nobreak >nul
exit
