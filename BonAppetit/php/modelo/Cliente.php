<?php
// Usuario que pide y califica platos. Su id es el codigo que le da al personal para hacer un pedido.
final class Cliente extends Usuario
{
    public function rol(): string { return 'Cliente'; }
    public function paginaInicio(): string { return 'carta.html'; }
}
