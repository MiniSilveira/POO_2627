#ifndef ENGENHEIRO_H
#define ENGENHEIRO_H

#include <string>

class Maquina;

class Engenheiro {
public:
    Engenheiro(int id, const std::string &nome);

    int getId() const;
    const std::string &getNome() const;
    Maquina *getMaquina() const;
    bool estaLivre() const;

    void associa(Maquina *novaMaquina);
    void liberta();

private:
    int id;
    std::string nome;
    Maquina *maquina;
};

#endif