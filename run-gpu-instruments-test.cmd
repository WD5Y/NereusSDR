@echo off
rem GPU-instruments measurement build: CPU spectrum + offscreen instrument overlay.
rem Close the installed NereusSDR first; both use the same settings file.
set "PATH=C:\Qt\6.12.0\msvc2022_64\bin;C:\NereusSDR-wd5y-2026.12.3\build\Release;C:\NereusSDR-wd5y-2026.12.3\third_party\fftw3\bin;C:\Program Files\OpenSSL-Win64\bin;%PATH%"
start "" "C:\NereusSDR-wd5y-2026.12.3\build\Release\NereusSDR.exe"
