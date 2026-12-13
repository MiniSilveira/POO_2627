#ifndef FABRICA_H
#define FABRICA_H

#include "Maquina.h"
#include "Terreno.h"
#include <map>

#include <cstddef>
#include <string>

class Ecra;
class Engenheiro;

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

    bool melhorar(int linha, int coluna, std::string &erro);

    bool grava(const std::string &nome, std::string &erro);
    bool recupera(const std::string &nome, std::string &erro);

    bool contratar(const std::string &nome, int &id, std::string &erro);
    bool atribuir(int id, int linha, int coluna, std::string &erro);
    bool despedir(int id, std::string &erro);

    int getNumeroEngenheiros() const;
    std::string engenheirosDe(const Maquina *maquina) const;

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
    int enviados[7];



    Terreno **grelha;

    Maquina **maquinas;
    int numMaquinas;
    int capMaquinas;

    Engenheiro **engenheiros;
    int numEngenheiros;
    int capEngenheiros;
    int proximoId;

    int numEventos;
    std::string ultimoEvento;
    std::string resumoEventos;

    std::map<std::string, Fabrica *> copias;

    void inicializarGrelha(int novasLinhas, int novasColunas);
    void libertaGrelha();
    void colocarElementosAleatorios();
    void registaEnvio(Item *item);

    void colocarTipo(
    TipoTerreno tipo,
    int numero,
    const int *posicoes,
    int &proximaPosicao


);

    Engenheiro *procuraEngenheiro(int id) const;
    void pagaSalarios();
    void verificaCreditos();

    void adicionaMaquina(Maquina *nova);
    void registaEvento(const std::string &mensagem);

    void copiaDe(const Fabrica &origem);
};

#endif