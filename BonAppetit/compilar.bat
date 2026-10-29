@echo off
rem Compila Bon Appetit en Windows con MinGW-w64 (g++ de MSYS2). Deja BonAppetit.exe en esta carpeta.
rem Necesita MySQL Server instalado: usa su carpeta include\ y lib\ (libmysql).

if "%MYSQL_DIR%"=="" set MYSQL_DIR=C:\Program Files\MySQL\MySQL Server 8.4
if exist C:\msys64\mingw64\bin\g++.exe set PATH=C:\msys64\mingw64\bin;%PATH%

if not exist "%MYSQL_DIR%\include\mysql.h" (
    echo No se encontro MySQL en "%MYSQL_DIR%". Define MYSQL_DIR con la carpeta de MySQL Server.
    goto error
)

echo Compilando Bon Appetit...
g++ -std=c++17 -O2 -D_WIN32_WINNT=0x0A00 -I"%MYSQL_DIR%\include" ^
    src\main.cpp ^
    src\modelo\Plato.cpp src\modelo\Mesa.cpp src\modelo\Pedido.cpp ^
    src\datos\BaseDatos.cpp src\datos\RepositorioPlatos.cpp src\datos\RepositorioLocales.cpp ^
    src\datos\RepositorioMesas.cpp src\datos\RepositorioPedidos.cpp src\datos\RepositorioUsuarios.cpp ^
    src\datos\RepositorioValoraciones.cpp src\datos\RepositorioPerfiles.cpp src\datos\RepositorioModelo.cpp ^
    src\servicio\Recomendador.cpp src\servicio\ModeloIA.cpp ^
    src\controladores\ControladorLocales.cpp src\controladores\ControladorPlatos.cpp ^
    src\controladores\ControladorMesas.cpp src\controladores\ControladorPedidos.cpp ^
    src\controladores\ControladorRecomendador.cpp src\controladores\ControladorSesion.cpp ^
    "%MYSQL_DIR%\lib\libmysql.dll" -o BonAppetit.exe -static ^
     || goto error

rem El .exe necesita libmysql.dll (y sus dll de OpenSSL) a su lado.
copy /Y "%MYSQL_DIR%\lib\libmysql.dll" . >nul
for %%f in ("%MYSQL_DIR%\bin\libcrypto*.dll" "%MYSQL_DIR%\bin\libssl*.dll") do copy /Y "%%f" . >nul

echo.
echo Listo. Ejecuta BonAppetit.exe
goto fin

:error
echo.
echo No se pudo compilar. Revisa que g++ (MinGW-w64) este instalado y en el PATH.

:fin
pause


