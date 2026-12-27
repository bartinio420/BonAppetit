# Bon Appetit en un solo contenedor: Apache + PHP, el recomendador C++ y MariaDB.
# Es para la demo: la base se crea con datos de ejemplo cada vez que parte el contenedor.
FROM php:8.3-apache-bookworm AS compilar
RUN apt-get update && apt-get install -y --no-install-recommends g++ libmariadb-dev
WORKDIR /c
COPY BonAppetit/libs libs
COPY BonAppetit/src src
# Se deja el nombre BonAppetit.exe porque php/config.php lo busca asi; en Linux la extension da lo mismo.
RUN g++ -std=c++17 -O2 $(mariadb_config --include) $(find src -name '*.cpp') -o BonAppetit.exe $(mariadb_config --libs)

FROM php:8.3-apache-bookworm
RUN apt-get update && apt-get install -y --no-install-recommends mariadb-server libmariadb3 tzdata \
 && rm -rf /var/lib/apt/lists/* && docker-php-ext-install pdo_mysql
WORKDIR /app
COPY BonAppetit/php BonAppetit/php
COPY BonAppetit/public BonAppetit/public
COPY BonAppetit/sembrar_valoraciones.sql BonAppetit/
COPY ia/modelo ia/modelo
COPY --from=compilar /c/BonAppetit.exe BonAppetit/BonAppetit.exe
COPY arranque.sh demo.sql despliegue/
# Solo se publica la carpeta public/
RUN sed -i 's#/var/www/html#/app/BonAppetit/public#' /etc/apache2/sites-available/000-default.conf \
 && printf '<Directory /app/BonAppetit/public>\n  Require all granted\n  Options -Indexes\n  DirectoryIndex login.html\n</Directory>\nServerName localhost\n' > /etc/apache2/conf-enabled/bonappetit.conf \
 && sed -i 's/\r$//' despliegue/arranque.sh
# Hora de Chile: la caja cuenta las ventas del dia
ENV PORT=10000 TZ=America/Santiago
CMD ["bash", "despliegue/arranque.sh"]
