<?php
// Clave de una cuenta. Nunca se guarda en texto: solo la sal y SHA-256(sal + clave).
final class Credencial
{
    public function __construct(public readonly string $sal, public readonly string $hash) {}

    /** Credencial nueva, con su propia sal al azar. */
    public static function nueva(string $clave): self
    {
        $sal = bin2hex(random_bytes(16));
        return new self($sal, self::cifrar($sal, $clave));
    }

    public function coincide(string $clave): bool
    {
        return hash_equals($this->hash, self::cifrar($this->sal, $clave));
    }

    private static function cifrar(string $sal, string $clave): string
    {
        return hash('sha256', $sal . $clave);
    }
}
