@echo off
rem ============================================================
rem Start mock RIS services (for device MPPS/Worklist testing):
rem   1) Worklist SCP : wlmscpfs on port 4243 (data: worklist_demo)
rem   2) MPPS SCP     : mppsscp  on port 4244 (AET MPPS_SCP)
rem Port 4242 is reserved by local Orthanc, do not use it here.
rem Each service opens in its own window. Close the window to stop.
rem ============================================================
setlocal

rem ---- adjust these paths if running on another machine ----
set DCMTK_BIN=C:\Users\u146160\source\repos\dcmtk\build\bin\Debug
set MPPS_SCP=C:\Users\u146160\source\workspace\connect_dimse\mpps_tools\mppsscp.exe
set WORKLIST_DIR=%~dp0worklist_demo
set WL_PORT=4243
set MPPS_PORT=4244
set MPPS_AET=MPPS_SCP

if not exist "%DCMTK_BIN%\wlmscpfs.exe" (
  echo E: wlmscpfs.exe not found: %DCMTK_BIN%
  goto :fail
)
if not exist "%MPPS_SCP%" (
  echo E: mppsscp.exe not found: %MPPS_SCP%
  goto :fail
)
if not exist "%WORKLIST_DIR%\CT_ROOM1\worklist.wl" (
  echo E: worklist data not found: %WORKLIST_DIR%\CT_ROOM1\worklist.wl
  goto :fail
)

rem wlmscpfs requires an existing lockfile in each AE subdirectory.
if not exist "%WORKLIST_DIR%\CT_ROOM1\lockfile" type nul > "%WORKLIST_DIR%\CT_ROOM1\lockfile"

rem Stop stale instances of the same mock services (mock tools only).
taskkill /f /im wlmscpfs.exe >nul 2>&1
taskkill /f /im mppsscp.exe >nul 2>&1

start "Worklist SCP %WL_PORT% (wlmscpfs)" "%DCMTK_BIN%\wlmscpfs.exe" -s -dfr -dfp "%WORKLIST_DIR%" %WL_PORT%
start "MPPS SCP %MPPS_PORT% (mppsscp)" "%MPPS_SCP%" --port %MPPS_PORT% --aet %MPPS_AET%

echo I: Worklist SCP started: port %WL_PORT%, Called AE = CT_ROOM1
echo I: MPPS SCP started:     port %MPPS_PORT%, AET = %MPPS_AET%
echo I: Close the two service windows to stop them.
exit /b 0

:fail
exit /b 1
