#include "Engenheiro.h"

Engenheiro::Engenheiro(int id, const std::string &nome)
    : id(id), nome(nome), maquina(nullptr) {
}

int Engenheiro::getId() const {
    return id;
}

const std::string &Engenheiro::getNome() const {
    return nome;
}

Maquina *Engenheiro::getMaquina() const {
    return maquina;
}

bool Engenheiro::estaLivre() const {
    return maquina == nullptr;
}

void Engenheiro::associa(Maquina *novaMaquina) {
    maquina = novaMaquina;
}

void Engenheiro::liberta() {
    maquina = nullptr;
}