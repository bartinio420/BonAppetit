<?php
// Registro de lo que hace el personal. Solo el Administrador lo ve.
final class RepositorioAuditoria extends Repositorio
{
    public function registrar(Usuario $actor, string $accion): void
    {
        $this->bd->prepare('INSERT INTO auditoria (usuario_id, accion) VALUES (?, ?)')->execute([$actor->id, $accion]);
    }

    /** @return RegistroAuditoria[] */
    public function recientes(int $limite = 200): array
    {
        $q = $this->bd->prepare("SELECT DATE_FORMAT(a.creado, '%d-%m-%Y %H:%i') AS fecha, COALESCE(u.nombre, '') AS usuario, a.accion
                                 FROM auditoria a LEFT JOIN usuarios u ON u.id = a.usuario_id ORDER BY a.id DESC LIMIT ?");
        $q->bindValue(1, $limite, PDO::PARAM_INT);
        $q->execute();
        return array_map(fn($f) => new RegistroAuditoria($f['fecha'], $f['usuario'], $f['accion']), $q->fetchAll());
    }
}
