#pragma once
#include <string>
#include <vector>

// Separa un texto en palabras en minuscula y sin tildes ("Ají, limón" -> "aji", "limon").
std::vector<std::string> separarPalabras(const std::string& texto);
