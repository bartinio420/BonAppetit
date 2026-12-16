<?php
// Consulta del registro de acciones del personal. Solo lo ve el Administrador.
final class ControladorAuditoria
{
    public function __construct(private RepositorioAuditoria $auditoria, private Autorizacion $autorizacion) {}

    public function listar(int $uid): array
    {
        $this->autorizacion->auditor($uid);
        return ['registros' => $this->auditoria->recientes()];
    }
}
