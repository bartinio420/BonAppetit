@echo off
rem Levanta MySQL para Bon Appetit (sin instalarlo como servicio). Dejar esta ventana abierta.
rem Los datos quedan en %LOCALAPPDATA%\BonAppetit\mysql. Usuario root sin clave, solo desde este PC.

if "%MYSQL_DIR%"=="" set MYSQL_DIR=C:\Program Files\MySQL\MySQL Server 8.4
set DATOS=%LOCALAPPDATA%\BonAppetit\mysql

if not exist "%DATOS%\mysql" (
    echo Creando la base de datos por primera vez...
    "%MYSQL_DIR%\bin\mysqld.exe" --initialize-insecure --datadir="%DATOS%" || goto error
)

echo MySQL escuchando en 127.0.0.1:3306 (cerrar esta ventana para detenerlo)
"%MYSQL_DIR%\bin\mysqld.exe" --datadir="%DATOS%" --bind-address=127.0.0.1 --port=3306 --console
goto fin

:error
echo No se pudo iniciar MySQL. Revisa que este instalado en "%MYSQL_DIR%".
pause

:fin
