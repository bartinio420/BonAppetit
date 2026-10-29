<?php
// Registro de clientes y su perfil (alergias + preferencias de comida). Aqui PHP escribe en MySQL.
final class ControladorPerfil
{
    public function __construct(private PDO $bd) {}

    public function alergenos(): array
    {
        return $this->bd->query('SELECT id, nombre FROM alergenos ORDER BY nombre')->fetchAll();
    }

    public function registrar(array $d): void
    {
        $rut = Validador::normalizarRut((string) ($d['rut'] ?? ''));
        $nombre = trim((string) ($d['nombre'] ?? ''));
        $correo = strtolower(trim((string) ($d['correo'] ?? '')));
        $clave = (string) ($d['clave'] ?? '');

        if ($nombre === '' || $rut === '' || $correo === '' || $clave === '') {
            throw new ErrorApi('Debe rellenar todos los campos obligatorios');
        }
        if (!Validador::rut($rut) || !Validador::correo($correo) || !Validador::nombre($nombre)) {
            throw new ErrorApi('El formato de algún dato no es válido');
        }
        if (!Validador::clave($clave)) {
            throw new ErrorApi('La contraseña debe tener al menos 8 caracteres, con letras y números');
        }
        if (empty($d['consentimiento'])) {
            throw new ErrorApi('Debe aceptar el uso de sus datos para guardar sus alergias');
        }
        $alergias = $this->alergiasValidas($d);

        $repetido = $this->bd->prepare('SELECT 1 FROM usuarios WHERE usuario = ? OR correo = ?');
        $repetido->execute([$rut, $correo]);
        if ($repetido->fetch()) {
            throw new ErrorApi('El RUT o el correo ya se encuentran registrados', 409);
        }

        $sal = bin2hex(random_bytes(16));  // misma formula que RepositorioUsuarios.cpp: SHA-256(sal + clave)
        $this->bd->beginTransaction();
        try {
            $this->bd->prepare('INSERT INTO usuarios (usuario, nombre, correo, rol, sal, clave_hash, consentimiento)
                                VALUES (?, ?, ?, "Cliente", ?, ?, NOW())')
                ->execute([$rut, $nombre, $correo, $sal, hash('sha256', $sal . $clave)]);
            $id = (int) $this->bd->lastInsertId();
            $this->guardarPerfil($id, $alergias, $d);
            $this->bd->commit();
        } catch (Throwable $e) {
            $this->bd->rollBack();
            throw $e;
        }
    }

    public function obtener(int $uid): array
    {
        $u = $this->bd->prepare('SELECT usuario AS rut, nombre, correo, rol FROM usuarios WHERE id = ?');
        $u->execute([$uid]);
        $perfil = $u->fetch();

        $a = $this->bd->prepare('SELECT alergeno_id FROM usuario_alergias WHERE usuario_id = ?');
        $a->execute([$uid]);
        $perfil['alergias'] = array_map('intval', $a->fetchAll(PDO::FETCH_COLUMN));

        $p = $this->bd->prepare('SELECT vegetariano, sin_gluten, picante_maximo, presupuesto
                                 FROM usuario_preferencias WHERE usuario_id = ?');
        $p->execute([$uid]);
        $perfil['preferencias'] = $p->fetch() ?: ['vegetariano' => 0, 'sin_gluten' => 0, 'picante_maximo' => 3, 'presupuesto' => 0];
        return $perfil;
    }

    public function actualizar(int $uid, array $d): void
    {
        $alergias = $this->alergiasValidas($d);
        $this->bd->beginTransaction();
        try {
            $this->guardarPerfil($uid, $alergias, $d);
            $this->bd->commit();
        } catch (Throwable $e) {
            $this->bd->rollBack();
            throw $e;
        }
    }

    /** Alergias elegidas, o [] si marco "No tengo alergias". Obliga a decidir una de las dos. */
    private function alergiasValidas(array $d): array
    {
        $ids = array_values(array_unique(array_map('intval', (array) ($d['alergias'] ?? []))));
        if (!$ids && empty($d['sinAlergias'])) {
            throw new ErrorApi('Marque sus alergias o la opción "No tengo alergias"');
        }
        if ($ids && !empty($d['sinAlergias'])) {
            throw new ErrorApi('No puede marcar alergias y "No tengo alergias" a la vez');
        }
        if ($ids) {
            $marcas = implode(',', array_fill(0, count($ids), '?'));
            $existen = $this->bd->prepare("SELECT COUNT(*) FROM alergenos WHERE id IN ($marcas)");
            $existen->execute($ids);
            if ((int) $existen->fetchColumn() !== count($ids)) {
                throw new ErrorApi('Alérgeno no válido');
            }
        }
        return $ids;
    }

    private function guardarPerfil(int $uid, array $alergias, array $d): void
    {
        $picante = (int) ($d['picanteMaximo'] ?? 3);
        $presupuesto = (int) ($d['presupuesto'] ?? 0);
        if ($picante < 0 || $picante > 3 || $presupuesto < 0 || $presupuesto > 1000000) {
            throw new ErrorApi('El formato de algún dato no es válido');
        }
        $this->bd->prepare('INSERT INTO usuario_preferencias (usuario_id, vegetariano, sin_gluten, picante_maximo, presupuesto)
                            VALUES (?, ?, ?, ?, ?)
                            ON DUPLICATE KEY UPDATE vegetariano = VALUES(vegetariano), sin_gluten = VALUES(sin_gluten),
                                picante_maximo = VALUES(picante_maximo), presupuesto = VALUES(presupuesto)')
            ->execute([$uid, empty($d['vegetariano']) ? 0 : 1, empty($d['sinGluten']) ? 0 : 1, $picante, $presupuesto]);

        $this->bd->prepare('DELETE FROM usuario_alergias WHERE usuario_id = ?')->execute([$uid]);
        $ins = $this->bd->prepare('INSERT INTO usuario_alergias (usuario_id, alergeno_id) VALUES (?, ?)');
        foreach ($alergias as $id) {
            $ins->execute([$uid, $id]);
        }
    }
}
