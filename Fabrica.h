#ifndef FABRICA_H
#define FABRICA_H

#include "Maquina.h"
#include "Terreno.h"

#include <cstddef>
#include <string>

class Ecra;

class Fabrica {
public:
    Fabrica();
    ~Fabrica();

    Fabrica(const Fabrica &) = delete;
    Fabrica &operator=(const Fabrica &) = delete;

    bool criar(int linhas, int colunas);
    bool carregar(const std::string &nomeFicheiro);

    int getLinhas() const;
    int getColunas() const;
    int getCreditos() const;
    int getInstante() const;

    bool posicaoValida(int linha, int coluna) const;

    const Terreno &getTerreno(int linha, int coluna) const;

    const Maquina *getMaquina(int linha, int coluna) const;
    std::size_t getNumeroMaquinas() const;

    bool comprar(
        char tipo,
        int linha,
        int coluna,
        char direcao,
        std::string &erro
    );

    bool vender(
        int linha,
        int coluna,
        std::string &erro
    );

    bool rodar(
        int linha,
        int coluna,
        char direcao,
        std::string &erro
    );

    void mostra(Ecra &ecra) const;

    void mostraEstado() const;

    Maquina *getMaquina(int linha, int coluna);

    bool avancar(
        int numeroInstantes,
        Ecra &ecra,
        std::string &erro
    );

private:
    int linhas;
    int colunas;
    int creditos;
    int instante;

    Terreno **grelha;

    Maquina **maquinas;
    int numMaquinas;
    int capMaquinas;

    int numEventos;
    std::string ultimoEvento;
    std::string resumoEventos;

    void inicializarGrelha(int novasLinhas, int novasColunas);
    void libertaGrelha();
    void colocarElementosAleatorios();

    void colocarTipo(
    TipoTerreno tipo,
    int numero,
    const int *posicoes,
    int &proximaPosicao
);

    void adicionaMaquina(Maquina *nova);
    void registaEvento(const std::string &mensagem);
};

#endif