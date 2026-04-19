@echo off
chcp 65001 >nul
title SDV Feature Flag Platform - Launcher

echo ==========================================
echo  SDV Feature Flag Platform - Full Start
echo ==========================================
echo.

:: ── 1. Docker (External System) ──────────────
echo [1/2] Docker 컨테이너 기동 (PostgreSQL + Unleash + Test UI)...
docker compose -f "%~dp0docker\docker-compose.yml" up -d --build
if %errorlevel% neq 0 (
    echo [ERROR] Docker 기동 실패. Docker Desktop이 실행 중인지 확인하세요.
    pause
    exit /b 1
)
echo [OK] Docker 컨테이너 기동 완료
echo.

:: Unleash 서버 기동 대기
echo Unleash 서버 기동 대기 중...
timeout /t 5 /nobreak >nul
echo.

:: ── 2. SdvPlatform (Vehicle HPC) ────────────
echo [2/2] WSL에서 SdvPlatform 실행...

:: 기존 프로세스 정리
wsl -d Ubuntu -u root -- bash -c "pkill -f SdvPlatform 2>/dev/null"
timeout /t 2 /nobreak >nul

:: 새 터미널에서 SdvPlatform 실행
start "SdvPlatform" cmd /k wsl -d Ubuntu -u root -- bash -c "cd /mnt/c/Users/swarc/Documents/Programming/cursor/sdv-feature-flag-platform/build && ./SdvPlatform ../config/SdvPlatform.conf"

:: 기동 대기
echo 플랫폼 기동 대기 (10초)...
timeout /t 10 /nobreak >nul

echo.
echo ==========================================
echo  All Systems Running!
echo ==========================================
echo.
echo  [External System - Docker]
echo    PostgreSQL    : localhost:5432
echo    Unleash Server: http://localhost:4242
echo    Test UI       : http://localhost:8080
echo.
echo  [Vehicle HPC - WSL]
echo    SdvPlatform   : 별도 터미널 창 확인
echo    EventBus      : localhost:50051
echo.
echo  브라우저에서 http://localhost:8080 을 여세요.
echo ==========================================
echo.

:: 브라우저 자동 열기
start http://localhost:8080

exit
