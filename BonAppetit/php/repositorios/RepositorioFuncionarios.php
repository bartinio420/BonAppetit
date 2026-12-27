<?php
// Fichas de los funcionarios (y la cuenta de acceso que se crea junto con cada una).
final class RepositorioFuncionarios extends Repositorio
{
    /** Con esto y armar() se lee un Funcionario; tambien lo usa RepositorioSolicitudes. */
    public const COLUMNAS = "f.id, f.usuario_id, f.nombres, f.apellidos, f.rut, f.nacimiento, f.telefono,
        f.emergencia, f.genero, COALESCE(u.correo, '') AS correo, f.cargo, f.activo, u.usuario";
    public const TABLAS = 'funcionarios f JOIN usuarios u ON u.id = f.usuario_id';

    private const SELECT = 'SELECT ' . self::COLUMNAS . ' FROM ' . self::TABLAS . ' ';

    /** @return Funcionario[] */
    public function listar(): array
    {
        return array_map([self::class, 'armar'], $this->bd->query(self::SELECT . 'ORDER BY f.apellidos, f.nombres')->fetchAll());
    }

    public function buscar(int $id): ?Funcionario
    {
        $q = $this->bd->prepare(self::SELECT . 'WHERE f.id = ?');
        $q->execute([$id]);
        $fila = $q->fetch();
        return $fila ? self::armar($fila) : null;
    }

    public function buscarPorUsuario(int $usuarioId): ?Funcionario
    {
        $q = $this->bd->prepare(self::SELECT . 'WHERE f.usuario_id = ?');
        $q->execute([$usuarioId]);
        $fila = $q->fetch();
        return $fila ? self::armar($fila) : null;
    }

    public function rutOCorreoEnUso(string $rut, string $correo): bool
    {
        $q = $this->bd->prepare('SELECT 1 FROM usuarios WHERE usuario = ? OR correo = ?
                                 UNION SELECT 1 FROM funcionarios WHERE rut = ?');
        $q->execute([$rut, $correo, $rut]);
        return (bool) $q->fetch();
    }

    public function rutEnUso(string $rut, int $excluirUsuarioId): bool
    {
        $q = $this->bd->prepare('SELECT 1 FROM usuarios WHERE usuario = ? AND id <> ?
                                 UNION SELECT 1 FROM funcionarios WHERE rut = ? AND usuario_id <> ?');
        $q->execute([$rut, $excluirUsuarioId, $rut, $excluirUsuarioId]);
        return (bool) $q->fetch();
    }

    public function contarAdministradoresActivos(): int
    {
        return (int) $this->bd->query("SELECT COUNT(*) FROM funcionarios WHERE cargo = 'Administrador' AND activo = 1")->fetchColumn();
    }

    /** Crea la cuenta (entra con su RUT) y la ficha juntas. */
    public function crear(Funcionario $f, Credencial $clave): void
    {
        $this->transaccion(function () use ($f, $clave) {
            $this->bd->prepare("INSERT INTO usuarios (usuario, nombre, correo, rol, sal, clave_hash) VALUES (?, ?, ?, 'Personal', ?, ?)")
                ->execute([$f->dato('rut'), $f->nombreCompleto(), $f->correo, $clave->sal, $clave->hash]);
            $this->bd->prepare('INSERT INTO funcionarios (usuario_id, nombres, apellidos, rut, nacimiento, telefono, emergencia, genero, cargo)
                                VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)')
                ->execute([(int) $this->bd->lastInsertId(), $f->dato('nombres'), $f->dato('apellidos'), $f->dato('rut'), $f->nacimiento,
                           $f->telefono, $f->emergencia, $f->dato('genero'), $f->cargo->nombre()]);
        });
    }

    public function guardarActivo(Funcionario $f): void
    {
        $this->bd->prepare('UPDATE funcionarios SET activo = ? WHERE id = ?')->execute([(int) $f->estaActivo(), $f->id]);
    }

    /** Guarda los datos sensibles en la ficha y en la cuenta. Si la cuenta entra con el RUT, el RUT nuevo pasa a ser su usuario
        (por eso la cuenta va primero: todavia se puede comparar con el RUT anterior de la ficha). */
    public function guardarDatos(Funcionario $f): void
    {
        $this->transaccion(function () use ($f) {
            $this->bd->prepare('UPDATE ' . self::TABLAS . ' SET u.usuario = IF(u.usuario = f.rut, ?, u.usuario), u.nombre = ? WHERE f.id = ?')
                ->execute([$f->dato('rut'), $f->nombreCompleto(), $f->id]);
            $this->bd->prepare('UPDATE funcionarios SET nombres = ?, apellidos = ?, genero = ?, rut = ? WHERE id = ?')
                ->execute([$f->dato('nombres'), $f->dato('apellidos'), $f->dato('genero'), $f->dato('rut'), $f->id]);
        });
    }

    public static function armar(array $f): Funcionario
    {
        return new Funcionario($f['id'], $f['usuario_id'], $f['nombres'], $f['apellidos'], $f['rut'], $f['nacimiento'], $f['telefono'],
            $f['emergencia'], $f['genero'], $f['correo'], Cargo::crear($f['cargo']), (bool) $f['activo'], $f['usuario']);
    }
}
