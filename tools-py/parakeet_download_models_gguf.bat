@echo off
setlocal
call "%~dp0parakeet_download_models_py.bat" --format gguf %*
exit /b %errorlevel%
