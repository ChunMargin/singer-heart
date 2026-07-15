@echo off
title ESP32 MIDI Auto Converter
echo ==========================================
echo    ESP32 MIDI Auto Converter
echo ==========================================
echo.

:: Cek apakah library mido sudah terinstall
python -c "import mido" >nul 2>&1
if %errorlevel% neq 0 (
    echo Library 'mido' belum terinstall. Menginstall secara otomatis...
    pip install mido
    echo.
    echo Installasi selesai!
    echo.
)

echo Pastikan file 'bass.mid' dan 'sopran.mid' ada di folder ini!
echo.
python midi_parser.py
echo.
pause
