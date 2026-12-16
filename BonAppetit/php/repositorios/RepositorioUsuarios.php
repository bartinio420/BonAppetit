<?php
// Cuentas de acceso. Un funcionario desactivado no existe para el sistema (no entra ni tiene sesion valida).
final class RepositorioUsuarios extends Repositorio
{
    private const SELECT = "SELECT u.id, u.usuario, u.nombre, u.correo, u.rol, f.cargo, u.sal, u.clave_hash FROM usuarios u
                            LEFT JOIN funcionarios f ON f.usuario_id = u.id
                            WHERE (u.rol <> 'Personal' OR f.activo = 1) AND ";

    public function buscar(int $id): ?Usuario
    {
        $q = $this->bd->prepare(self::SELECT . 'u.id = ?');
        $q->execute([$id]);
        $fila = $q->fetch();
        return $fila ? $this->armar($fila) : null;
    }

    public function porCredenciales(string $usuario, string $clave): ?Usuario
    {
        $q = $this->bd->prepare(self::SELECT . 'u.usuario = ?');
        $q->execute([$usuario]);
        $fila = $q->fetch();
        return $fila && (new Credencial($fila['sal'], $fila['clave_hash']))->coincide($clave) ? $this->armar($fila) : null;
    }

    public function enUso(string $rut, string $correo): bool
    {
        $q = $this->bd->prepare('SELECT 1 FROM usuarios WHERE usuario = ? OR correo = ?');
        $q->execute([$rut, $correo]);
        return (bool) $q->fetch();
    }

    /** Crea la cuenta (el cliente ya acepto el uso de sus datos) y devuelve su id. */
    public function crearCliente(Cliente $c, Credencial $clave): int
    {
        $this->bd->prepare("INSERT INTO usuarios (usuario, nombre, correo, rol, sal, clave_hash, consentimiento) VALUES (?, ?, ?, ?, ?, ?, NOW())")
            ->execute([$c->usuario, $c->nombre, $c->correo, $c->rol(), $clave->sal, $clave->hash]);
        return (int) $this->bd->lastInsertId();
    }

    private function armar(array $f): Usuario
    {
        return $f['rol'] === 'Personal'
            ? new Personal($f['id'], $f['usuario'], $f['nombre'], $f['correo'], Cargo::crear($f['cargo']))
            : new Cliente($f['id'], $f['usuario'], $f['nombre'], $f['correo']);
    }
}
