-- Datos de ENTRENAMIENTO de ejemplo: 10 clientes demo x 14 platos = 140 valoraciones con comentario.
-- Uso (despues de `php php/instalar.php`):  mysql -u root bonappetit < sembrar_valoraciones.sql
-- Luego pulsar "Entrenar modelo" en admin.html. Se puede repetir sin duplicar (INSERT IGNORE).
-- Borrar: DELETE FROM usuarios WHERE usuario LIKE 'demo%';  (las valoraciones caen en cascada)
-- Notas y comentarios son inventados: sirven para probar el flujo, NO para el modelo de produccion.
SET NAMES utf8mb4;

INSERT IGNORE INTO usuarios (usuario, nombre, rol, sal, clave_hash)
SELECT CONCAT('demo', n), CONCAT('Cliente demo ', n), 'Cliente', MD5(RAND()), SHA2(MD5(RAND()), 256)
FROM (SELECT 1 n UNION SELECT 2 UNION SELECT 3 UNION SELECT 4 UNION SELECT 5 UNION SELECT 6
      UNION SELECT 7 UNION SELECT 8 UNION SELECT 9 UNION SELECT 10) t;

-- La nota sale de una mezcla fija usuario/plato; el comentario sale de la nota (3 variantes por nota).
INSERT IGNORE INTO valoraciones (usuario_id, plato_id, calificacion, comentario)
SELECT x.uid, x.pid, x.nota,
       ELT((x.nota - 1) * 3 + 1 + MOD(x.uid + x.pid, 3),
           'Estaba horrible, frío y salado', 'Pésimo, no lo recomiendo para nada', 'Muy malo, la comida llegó fría',
           'No estaba rico, bastante insípido', 'Regular, un poco caro para lo que es', 'Estaba duro y sin sabor',
           'Normal, ni bueno ni malo', 'Está bien, nada especial', 'Aceptable, pero no volvería a pedirlo',
           'Rico y bien servido, recomendable', 'Buena porción, sabroso', 'No está mal, bastante rico',
           'Excelente, delicioso y perfecto', 'Genial, sin duda lo recomiendo', 'Buenísimo, muy rico y a buen precio')
FROM (SELECT u.id AS uid, p.id AS pid, 1 + MOD(u.id * 7 + p.id * 3 + MOD(u.id * p.id, 5), 5) AS nota
      FROM usuarios u CROSS JOIN platos p WHERE u.usuario LIKE 'demo%') x;
