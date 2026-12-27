<?php
// Con que se paga un pedido. El valor es el texto que se guarda en la base de datos.
enum MedioPago: string
{
    case Efectivo = 'Efectivo';
    case Debito = 'Débito';
    case Credito = 'Crédito';
    case Transferencia = 'Transferencia';
}
