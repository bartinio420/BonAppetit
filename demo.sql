-- SOLO PARA LA DEMO. El recomendador no ofrece platos que Cocina no valido, y recien instalado no hay ninguno.
-- Esto los marca como validados por el usuario de prueba "cocina" (la matriz de alergenos es de ejemplo).
SET NAMES utf8mb4;
UPDATE platos SET validado_por = (SELECT id FROM usuarios WHERE usuario = 'cocina'), validado_en = NOW()
WHERE validado_por IS NULL;
INSERT INTO auditoria (usuario_id, accion)
SELECT id, 'Datos de demo: platos marcados como validados al instalar' FROM usuarios WHERE usuario = 'cocina';
