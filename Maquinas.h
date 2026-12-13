#ifndef MAQUINAS_H
#define MAQUINAS_H

#include "Maquina.h"
#include "Itens.h"
#include <vector>
#include <cstddef>

class Perfuradora : public Maquina {
public:
    Perfuradora(int linha, int coluna, char direcao);
    ~Perfuradora() override;

    Perfuradora(const Perfuradora &) = delete;
    Perfuradora &operator=(const Perfuradora &) = delete;

    char getSimbolo() const override;
    std::string getNome() const override;
    Maquina *clone() const override;

    std::string getDescricao() const override;

    Item *itemParaEntregar(int instante) const override;
    Item *retiraItem() override;
    std::string atua(int instante, Terreno &terreno) override;

    bool podeMelhorar() const override;
    int custoMelhoria() const override;
    void melhora() override;

private:
    Item *item;
    int instanteProducao;
    int progresso;
    int melhorias;

    int probabilidadePerda() const;
};

class Transportador : public Maquina {
public:
    Transportador(int linha, int coluna, char direcao);
    ~Transportador() override;

    Transportador(const Transportador &) = delete;
    Transportador &operator=(const Transportador &) = delete;

    char getSimbolo() const override;
    std::string getNome() const override;
    Maquina *clone() const override;

    std::string getDescricao() const override;

    bool aceita(const Item &item) const override;
    bool recebe(Item *item, int instante) override;

    Item *itemParaEntregar(int instante) const override;
    Item *retiraItem() override;

private:
    Item *item;
    int instanteRececao;
};

class Refinaria : public Maquina {
public:
    Refinaria(int linha, int coluna, char direcao);
    ~Refinaria() override;

    Refinaria(const Refinaria &) = delete;
    Refinaria &operator=(const Refinaria &) = delete;

    char getSimbolo() const override;
    std::string getNome() const override;
    Maquina *clone() const override;

    std::string getDescricao() const override;

    bool aceita(const Item &item) const override;
    bool recebe(Item *novoItem, int instante) override;
    Item *itemParaEntregar(int instante) const override;
    Item *retiraItem() override;
    std::string atua(int instante, Terreno &terreno) override;

private:
    MateriaPrima *entrada;
    Item *produto;
    int instanteRececao;
    int instanteProducao;
    int progresso;
};

class Oficina : public Maquina {
public:
    Oficina(int linha, int coluna, char direcao);
    ~Oficina() override;

    Oficina(const Oficina &) = delete;
    Oficina &operator=(const Oficina &) = delete;

    char getSimbolo() const override;
    std::string getNome() const override;
    Maquina *clone() const override;
    bool podeMelhorar() const override;
    int custoMelhoria() const override;
    void melhora() override;
    std::string getDescricao() const override;

    bool aceita(const Item &item) const override;
    bool recebe(Item *novoItem, int instante) override;
    Item *itemParaEntregar(int instante) const override;
    Item *retiraItem() override;
    std::string atua(int instante, Terreno &terreno) override;

private:
    std::vector<Item *> ingredientes;
    bool aProduzir;
    Item *produto;
    int instanteProducao;
    int progresso;
    int melhorias;

    static int quantidadeNaReceita(char simbolo);
    int quantidadeDe(char simbolo) const;
    int duracaoBase() const;
    void iniciaProducaoSePossivel();
};

class Silo : public Maquina {
public:
    Silo(int linha, int coluna, char direcao);
    ~Silo() override;

    Silo(const Silo &) = delete;
    Silo &operator =(const Silo &) = delete;

    char getSimbolo() const override;
    std::string getNome() const override;
    Maquina *clone() const override;
    bool podeMelhorar() const override;
    int custoMelhoria() const override;
    void melhora() override;
    std::string getDescricao() const override;

    bool aceita(const Item &item) const override;
    bool recebe(Item *item, int instante) override;

    Item *itemParaEntregar(int instante) const override;
    Item *retiraItem() override;

    const Item *consultaPrimeiro() const;
    std::size_t getNumeroItens() const;
    std::string atua(int instante, Terreno &terreno) override;

private:
    Item **itens;
    int *instantes;
    std::size_t numeroItens;

    void aumentaCapacidade();
    int probabilidadePerda() const;
    int melhorias;
};

class Lancador : public Maquina {
public:
    Lancador(int linha, int coluna, char direcao);
    ~Lancador() override;

    Lancador(const Lancador &) = delete;
    Lancador &operator=(const Lancador &) = delete;

    char getSimbolo() const override;
    std::string getNome() const override;
    Maquina *clone() const override;
    bool podeMelhorar() const override;
    int custoMelhoria() const override;
    void melhora() override;
    std::string getDescricao() const override;

    bool aceita(const Item &item) const override;
    bool recebe(Item *novoItem, int instante) override;
    Item *recolheLancado() override;
    std::string atua(int instante, Terreno &terreno) override;

private:
    Item *item;
    Item *lancado;
    int instanteRececao;
    int ultimoLancamento;
    int melhorias;

    int probabilidadePerda() const;
};

#endif