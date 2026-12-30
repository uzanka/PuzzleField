@echo off
rem Installs the 64-bit third-party libraries with vcpkg (classic mode).
rem Usage: setup_x64_libs.bat C:\path\to\vcpkg
if "%~1"=="" (
  echo Usage: %~nx0 ^<vcpkg folder^>
  exit /b 1
)
"%~1\vcpkg.exe" install --triplet x64-windows glew glfw3 zlib libpng libjpeg-turbo freetype libiconv curl openssl sqlite3 openal-soft libogg libvorbis mpg123 || exit /b 1
"%~1\vcpkg.exe" integrate install
