#pragma once
#include <string>
#include <vector>
#include "Scene.h"

// Requisito 1.2: todos os objetos no primeiro octante (x, y, z > 0).
// Usa a caixa envolvente de cada objeto; objetos ilimitados (plano infinito)
// sao listados como problema, pois nao ha como garantir a condicao.
// Retorna uma mensagem por objeto fora do primeiro octante (vazio = ok).
std::vector<std::string> checkFirstOctant(const Scene&);
