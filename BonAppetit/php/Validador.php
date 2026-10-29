<?php
// Mismas reglas que js/validacion.js: el navegador avisa rapido, pero el servidor es quien manda.
final class Validador
{
    public static function rut(string $rut): bool
    {
        if (!preg_match('/^\d{1,2}\.?\d{3}\.?\d{3}-[\dkK]$/', $rut)) {
            return false;
        }
        [$cuerpo, $dv] = explode('-', str_replace('.', '', $rut));
        $suma = 0;
        $factor = 2;
        for ($i = strlen($cuerpo) - 1; $i >= 0; $i--) {
            $suma += (int) $cuerpo[$i] * $factor;
            $factor = $factor === 7 ? 2 : $factor + 1;
        }
        $esperado = 11 - ($suma % 11);
        $esperado = $esperado === 11 ? '0' : ($esperado === 10 ? 'K' : (string) $esperado);
        return strtoupper($dv) === $esperado;
    }

    public static function correo(string $correo): bool
    {
        return strlen($correo) <= 120 && filter_var($correo, FILTER_VALIDATE_EMAIL) !== false;
    }

    public static function clave(string $clave): bool
    {
        return strlen($clave) >= 8 && preg_match('/[A-Za-z]/', $clave) && preg_match('/\d/', $clave);
    }

    public static function nombre(string $nombre): bool
    {
        $largo = mb_strlen(trim($nombre));
        return $largo >= 2 && $largo <= 80;
    }

    /** RUT siempre se guarda como 12345678-K (sin puntos, K mayuscula). */
    public static function normalizarRut(string $rut): string
    {
        return strtoupper(str_replace('.', '', $rut));
    }
}
