#!/bin/bash
# Parte la base, instala Bon Appetit y levanta Apache.
# Si existe BONAPPETIT_BD_HOST usa esa base (por ejemplo la de la universidad) y no levanta MariaDB.
set -e
cd /app/BonAppetit
export BONAPPETIT_MODELO=/app/ia/modelo

if [ -z "$BONAPPETIT_BD_HOST" ]; then
    export BONAPPETIT_BD_HOST=127.0.0.1 BONAPPETIT_BD_PUERTO=3306 BONAPPETIT_BD_NOMBRE=bonappetit BONAPPETIT_BD_USUARIO=bonappetit
    export BONAPPETIT_BD_CLAVE=$(head -c 16 /dev/urandom | od -An -tx1 | tr -d ' \n')
    mkdir -p /run/mysqld && chown mysql:mysql /run/mysqld
    # Memoria chica: el plan gratis de Render da 512 MB
    mariadbd --user=mysql --bind-address=127.0.0.1 --innodb-buffer-pool-size=32M --key-buffer-size=4M \
             --performance-schema=OFF --max-connections=30 &
    for i in $(seq 60); do mariadb-admin ping --silent 2>/dev/null && break; sleep 1; done
    mariadb -e "CREATE DATABASE IF NOT EXISTS bonappetit CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;
                CREATE USER IF NOT EXISTS 'bonappetit'@'127.0.0.1';
                CREATE USER IF NOT EXISTS 'bonappetit'@'localhost';
                ALTER USER 'bonappetit'@'127.0.0.1' IDENTIFIED BY '$BONAPPETIT_BD_CLAVE';
                ALTER USER 'bonappetit'@'localhost' IDENTIFIED BY '$BONAPPETIT_BD_CLAVE';
                GRANT ALL ON bonappetit.* TO 'bonappetit'@'127.0.0.1';
                GRANT ALL ON bonappetit.* TO 'bonappetit'@'localhost';"
    php php/instalar.php
    mariadb bonappetit < sembrar_valoraciones.sql
    mariadb bonappetit < /app/despliegue/demo.sql
    echo '{}' | ./BonAppetit.exe entrenar; echo
fi

sed -i "s/^Listen 80$/Listen $PORT/" /etc/apache2/ports.conf
sed -i "s/\*:80>/*:$PORT>/" /etc/apache2/sites-available/000-default.conf
exec apache2-foreground
