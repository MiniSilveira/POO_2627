#include "Fabrica.h"
#include "Ecra.h"
#include "Settings.h"
#include "Maquinas.h"




#include <fstream>
#include <sstream>
#include <string>
#include <iostream>
#include <limits>

// --------------------------------------------------
// Construtor
// --------------------------------------------------

namespace {

    int quantidadeDeposito() {
        return Settings::deposito_quantidade_min +
               std::rand() % (Settings::deposito_quantidade_max -
                              Settings::deposito_quantidade_min + 1);
    }

    bool validaMapa(
        const std::string &nomeFicheiro,
        int &novasLinhas,
        int &novasColunas
    ) {
        std::ifstream ficheiro(nomeFicheiro);

        if (!ficheiro.is_open()) {
            return false;
        }

        std::string linhaTexto;

        if (!std::getline(ficheiro, linhaTexto)) {
            return false;
        }

        std::istringstream cabecalho(linhaTexto);
        std::string excesso;

        if (!(cabecalho >> novasLinhas >> novasColunas)) {
            return false;
        }


        if (cabecalho >> excesso) {
            return false;
        }

        if (novasLinhas <= 0 || novasColunas <= 0 ||
            novasLinhas > Settings::fabrica_max_linhas ||
            novasColunas > Settings::fabrica_max_colunas) {
            return false;
            }

        for (int l = 0; l < novasLinhas; ++l) {
            if (!std::getline(ficheiro, linhaTexto)) {
                return false;
            }

            if (!linhaTexto.empty() && linhaTexto.back() == '\r') {
                linhaTexto.pop_back();
            }

            if (static_cast<int>(linhaTexto.size()) != novasColunas) {
                return false;
            }

            for (std::size_t i = 0; i < linhaTexto.size(); ++i) {
                const char simbolo = linhaTexto[i];

                if (simbolo != '.' && simbolo != '#' &&
                    simbolo != '%' && simbolo != '$' &&
                    simbolo != '~') {
                    return false;
                    }
            }
        }


        while (std::getline(ficheiro, linhaTexto)) {
            if (linhaTexto.find_first_not_of(" \t\r") !=
                std::string::npos) {
                return false;
                }
        }

        return !ficheiro.bad();
    }

}

Fabrica::Fabrica()
    : linhas(0),
      colunas(0),
      creditos(Settings::fabrica_creditos_iniciais),
      instante(0),
      grelha(nullptr),
      maquinas(nullptr),
      numMaquinas(0),
      capMaquinas(0),
      numEventos(0) {
}

Fabrica::~Fabrica() {
    for (int i = 0; i < numMaquinas; ++i) {
        delete maquinas[i];
    }
    delete[] maquinas;
    libertaGrelha();
}

// --------------------------------------------------
// Inicialização da grelha
// --------------------------------------------------

void Fabrica::libertaGrelha() {
    if (grelha != nullptr) {
        for (int l = 0; l < linhas; ++l) {
            delete[] grelha[l];
        }
        delete[] grelha;
        grelha = nullptr;
    }
}

void Fabrica::inicializarGrelha(int novasLinhas, int novasColunas) {
    libertaGrelha();

    linhas = novasLinhas;
    colunas = novasColunas;

    grelha = new Terreno *[linhas];
    for (int l = 0; l < linhas; ++l) {
        grelha[l] = new Terreno[colunas];
    }
}

// --------------------------------------------------
// Criação aleatória da fábrica
// --------------------------------------------------

bool Fabrica::criar(int novasLinhas, int novasColunas) {
    // Impede a criação de uma segunda fábrica.
    if (linhas != 0 || colunas != 0) {
        return false;
    }

    if (novasLinhas <= 0 || novasColunas <= 0 ||
        novasLinhas > Settings::fabrica_max_linhas ||
        novasColunas > Settings::fabrica_max_colunas) {
        return false;
    }

    const int totalElementos =
        Settings::fabrica_num_crateras +
        Settings::fabrica_num_depositos_ferro +
        Settings::fabrica_num_depositos_silicio +
        Settings::fabrica_num_depositos_gelo;

    // Todos os elementos configurados têm de caber na grelha.
    if (novasLinhas * novasColunas < totalElementos) {
        return false;
    }

    inicializarGrelha(novasLinhas, novasColunas);
    colocarElementosAleatorios();

    return true;
}

void Fabrica::colocarTipo(
    TipoTerreno tipo,
    int numero,
    const int *posicoes,
    int &proximaPosicao
) {
    for (int i = 0; i < numero; ++i) {
        const int indice = posicoes[proximaPosicao];
        ++proximaPosicao;

        const int linha = indice / colunas;
        const int coluna = indice % colunas;

        if (tipo == TipoTerreno::Cratera) {
            grelha[linha][coluna] = Terreno(tipo);
        } else {
            grelha[linha][coluna].setDeposito(tipo, quantidadeDeposito());
        }
    }
}

void Fabrica::colocarElementosAleatorios() {
    const int total = linhas * colunas;
    int *posicoes = new int[total];

    for (int i = 0; i < total; ++i) {
        posicoes[i] = i;
    }

    // Baralhar as posicoes (Fisher-Yates)
    for (int i = total - 1; i > 0; --i) {
        const int j = std::rand() % (i + 1);
        const int temporario = posicoes[i];
        posicoes[i] = posicoes[j];
        posicoes[j] = temporario;
    }

    int proximaPosicao = 0;

    colocarTipo(TipoTerreno::Cratera,
                Settings::fabrica_num_crateras,
                posicoes, proximaPosicao);
    colocarTipo(TipoTerreno::DepositoFerro,
                Settings::fabrica_num_depositos_ferro,
                posicoes, proximaPosicao);
    colocarTipo(TipoTerreno::DepositoSilicio,
                Settings::fabrica_num_depositos_silicio,
                posicoes, proximaPosicao);
    colocarTipo(TipoTerreno::DepositoGelo,
                Settings::fabrica_num_depositos_gelo,
                posicoes, proximaPosicao);

    delete[] posicoes;
}

// --------------------------------------------------
// Carregamento da fábrica a partir de um ficheiro
// --------------------------------------------------

bool Fabrica::carregar(const std::string &nomeFicheiro) {
    if (linhas != 0 || colunas != 0) {
        return false;
    }

    int novasLinhas = 0;
    int novasColunas = 0;

    // Primeira passagem: valida tudo sem alterar a fabrica.
    if (!validaMapa(nomeFicheiro, novasLinhas, novasColunas)) {
        return false;
    }

    // Segunda passagem: preenche a grelha.
    std::ifstream ficheiro(nomeFicheiro);

    if (!ficheiro.is_open()) {
        return false;
    }

    std::string linhaTexto;

    if (!std::getline(ficheiro, linhaTexto)) {
        return false;
    }

    inicializarGrelha(novasLinhas, novasColunas);

    for (int l = 0; l < linhas; ++l) {
        std::getline(ficheiro, linhaTexto);

        if (!linhaTexto.empty() && linhaTexto.back() == '\r') {
            linhaTexto.pop_back();
        }

        for (int c = 0; c < colunas; ++c) {
            switch (linhaTexto[c]) {
                case '.':
                    grelha[l][c] = Terreno(TipoTerreno::Solo);
                break;
                case '#':
                    grelha[l][c] = Terreno(TipoTerreno::Cratera);
                break;
                case '%':
                    grelha[l][c].setDeposito(
                        TipoTerreno::DepositoFerro, quantidadeDeposito());
                break;
                case '$':
                    grelha[l][c].setDeposito(
                        TipoTerreno::DepositoSilicio, quantidadeDeposito());
                break;
                case '~':
                    grelha[l][c].setDeposito(
                        TipoTerreno::DepositoGelo, quantidadeDeposito());
                break;
            }
        }
    }

    return true;
}

// --------------------------------------------------
// Métodos de consulta
// --------------------------------------------------

int Fabrica::getLinhas() const {
    return linhas;
}

int Fabrica::getColunas() const {
    return colunas;
}

int Fabrica::getCreditos() const {
    return creditos;
}

int Fabrica::getInstante() const {
    return instante;
}

bool Fabrica::posicaoValida(int linha, int coluna) const {
    return linha >= 0 &&
           linha < linhas &&
           coluna >= 0 &&
           coluna < colunas;
}

const Terreno &Fabrica::getTerreno(int linha, int coluna) const {
    return grelha[linha][coluna];
}

// --------------------------------------------------
// Apresentação da fábrica e do painel de estado
// --------------------------------------------------

const Maquina *Fabrica::getMaquina(int linha, int coluna) const {
    for (int i = 0; i < numMaquinas; ++i) { Maquina *maquina = maquinas[i];
        if (maquina->getLinha() == linha &&
            maquina->getColuna() == coluna) {
            return maquina;
        }
    }

    return nullptr;
}

std::size_t Fabrica::getNumeroMaquinas() const {
    return numMaquinas;
}

void Fabrica::adicionaMaquina(Maquina *nova) {
    if (numMaquinas == capMaquinas) {
        int novaCap = (capMaquinas == 0) ? 4 : capMaquinas * 2;
        Maquina **novoArray = new Maquina *[novaCap];

        for (int i = 0; i < numMaquinas; ++i) {
            novoArray[i] = maquinas[i];
        }

        delete[] maquinas;
        maquinas = novoArray;
        capMaquinas = novaCap;
    }

    maquinas[numMaquinas] = nova;
    ++numMaquinas;
}

void Fabrica::registaEvento(const std::string &mensagem) {
    ++numEventos;
    ultimoEvento = mensagem;
    resumoEventos += "- " + mensagem + "\n";
}

bool Fabrica::comprar(
    char tipo,
    int linha,
    int coluna,
    char direcao,
    std::string &erro
) {
    erro.clear();

    if (linhas == 0 || colunas == 0) {
        erro = "Cria ou carrega primeiro a fabrica.";
        return false;
    }

    if (!posicaoValida(linha, coluna)) {
        erro = "Posicao fora da fabrica.";
        return false;
    }

    if (direcao != 'c' && direcao != 'b' &&
        direcao != 'e' && direcao != 'd') {
        erro = "Direcao invalida. Usa c, b, e ou d.";
        return false;
    }

    if (getTerreno(linha, coluna).getTipo() == TipoTerreno::Cratera) {
        erro = "Nao podes colocar uma maquina numa cratera.";
        return false;
    }

    if (getMaquina(linha, coluna) != nullptr) {
        erro = "Ja existe uma maquina nessa posicao.";
        return false;
    }

    Maquina *nova = nullptr;

    switch (tipo) {
        case 'p':
            nova = new Perfuradora(linha, coluna, direcao);
        break;
        case 't':
            nova = new Transportador(linha, coluna, direcao);
        break;
        case 'r':
            nova = new Refinaria(linha, coluna, direcao);
        break;
        case 'o':
            nova = new Oficina(linha, coluna, direcao);
        break;
        case 's':
            nova = new Silo(linha, coluna, direcao);
        break;
        case 'l':
            nova = new Lancador(linha, coluna, direcao);
        break;
        default:
            erro = "Tipo de maquina invalido.";
        return false;
    }

    const int custo = nova->getCusto();

    if (creditos < custo) {
        delete nova;
        erro = "Creditos insuficientes.";
        return false;
    }

    adicionaMaquina(nova);
    creditos -= custo;

    return true;
}
void Fabrica::mostra(Ecra &ecra) const {
    ecra.limpa();

    if (linhas == 0 || colunas == 0) {
        ecra.moveCursorPara(0, 0);
        ecra.escreveString("A fabrica ainda nao foi criada.");
        ecra.mostra();
        return;
    }

    // Moldura com espaço para as réguas e para o terreno.
    ecra.desenhaMoldura(
        0,
        0,
        linhas + 3,
        colunas + 3
    );

    // Régua das colunas.
    for (int c = 0; c < colunas; ++c) {
        ecra.moveCursorPara(1, c + 2);
        ecra.escreveCaracter(static_cast<char>('A' + c));
    }

    // Régua das linhas e representação dos terrenos.
    for (int l = 0; l < linhas; ++l) {
        ecra.moveCursorPara(l + 2, 1);
        ecra.escreveCaracter(static_cast<char>('A' + l));

        for (int c = 0; c < colunas; ++c) {
            ecra.moveCursorPara(l + 2, c + 2);
            const Maquina *maquina = getMaquina(l, c);

            if (maquina != nullptr) {
                ecra.escreveCaracter(maquina->getSimbolo());
            } else {
                ecra.escreveCaracter(grelha[l][c].getSimbolo());
            }
        }
    }

    const int colunaPainel = colunas + 5;

    ecra.desenhaMoldura(
        0,
        colunaPainel,
        9,
        34
    );

    ecra.moveCursorPara(1, colunaPainel + 2);
    ecra.escreveString("Instante: " + std::to_string(instante));

    ecra.moveCursorPara(2, colunaPainel + 2);
    ecra.escreveString("Creditos: " + std::to_string(creditos));

    ecra.moveCursorPara(3, colunaPainel + 2);
    ecra.escreveString("Maquinas: " + std::to_string(getNumeroMaquinas()));

    ecra.moveCursorPara(4, colunaPainel + 2);
    ecra.escreveString("Engenheiros: 0");

    ecra.moveCursorPara(6, colunaPainel + 2);

    ecra.moveCursorPara(6, colunaPainel + 2);

    if (numEventos == 0) {
        ecra.escreveString("Sem eventos no ultimo instante.");
    } else {
        ecra.escreveString("Eventos: " + std::to_string(numEventos));

        ecra.moveCursorPara(7, colunaPainel + 2);
        ecra.escreveString(ultimoEvento.substr(0, 30));
    }

    ecra.mostra();
}

bool Fabrica::vender(
    int linha,
    int coluna,
    std::string &erro
) {
    erro.clear();

    if (linhas == 0 || colunas == 0) {
        erro = "Cria ou carrega primeiro a fabrica.";
        return false;
    }

    if (!posicaoValida(linha, coluna)) {
        erro = "Posicao fora da fabrica.";
        return false;
    }

    for (int i = 0; i < numMaquinas; ++i) {
        if (maquinas[i]->getLinha() == linha &&
            maquinas[i]->getColuna() == coluna) {

            const int valorVenda =
                maquinas[i]->getCusto() *
                Settings::maquina_percentagem_venda / 100;

            delete maquinas[i];

            for (int j = i; j < numMaquinas - 1; ++j) {
                maquinas[j] = maquinas[j + 1];
            }
            --numMaquinas;

            creditos += valorVenda;
            return true;
            }
    }

    erro = "Nao existe nenhuma maquina nessa posicao.";
    return false;
}

bool Fabrica::rodar(
    int linha,
    int coluna,
    char direcao,
    std::string &erro
) {
    erro.clear();

    if (linhas == 0 || colunas == 0) {
        erro = "Cria ou carrega primeiro a fabrica.";
        return false;
    }

    if (!posicaoValida(linha, coluna)) {
        erro = "Posicao fora da fabrica.";
        return false;
    }

    if (direcao != 'c' && direcao != 'b' &&
        direcao != 'e' && direcao != 'd') {
        erro = "Direcao invalida. Usa c, b, e ou d.";
        return false;
        }

    for (int i = 0; i < numMaquinas; ++i) { Maquina *maquina = maquinas[i];
        if (maquina->getLinha() == linha &&
            maquina->getColuna() == coluna) {

            return maquina->roda(direcao);
            }
    }

    erro = "Nao existe nenhuma maquina nessa posicao.";
    return false;
}

void Fabrica::mostraEstado() const {
    if (linhas == 0 || colunas == 0) {
        std::cout << "A fabrica ainda nao foi criada.\n";
        return;
    }

    std::cout
        << "Estado da fabrica\n"
        << "Dimensoes: " << linhas << " x " << colunas << '\n'
        << "Instante: " << instante << '\n'
        << "Creditos: " << creditos << '\n'
        << "Maquinas: " << numMaquinas << "\n\n";

    if ((numMaquinas == 0)) {
        std::cout << "Nao existem maquinas.\n\n";
    } else {
        for (int i = 0; i < numMaquinas; ++i) { Maquina *maquina = maquinas[i];
            std::cout << maquina->getDescricao() << '\n';
        }
    }

    std::cout
        << "Engenheiros: ainda nao implementados nesta etapa.\n"
        << "Envios para a Terra: ainda nao implementados nesta etapa.\n";

    std::cout << "\nResumo do ultimo instante:\n";

    if (numEventos == 0) {
        std::cout << "Sem eventos registados.\n";
    } else {
        std::cout << resumoEventos;
    }
    }


Maquina *Fabrica::getMaquina(int linha, int coluna) {
    for (int i = 0; i < numMaquinas; ++i) { Maquina *maquina = maquinas[i];
        if (maquina->getLinha() == linha &&
            maquina->getColuna() == coluna) {
            return maquina;
        }
    }

    return nullptr;
}

bool Fabrica::avancar(
    int numeroInstantes,
    Ecra &ecra,
    std::string &erro
) {
    erro.clear();

    if (linhas == 0 || colunas == 0) {
        erro = "Cria ou carrega primeiro a fabrica.";
        return false;
    }

    if (numeroInstantes <= 0) {
        erro = "O numero de instantes deve ser positivo.";
        return false;
    }

    if (numeroInstantes >
        std::numeric_limits<int>::max() - instante) {
        erro = "O numero indicado ultrapassa o limite do contador.";
        return false;
    }

    for (int passo = 0; passo < numeroInstantes; ++passo) {
        ++instante;
        numEventos = 0;
        ultimoEvento.clear();
        resumoEventos.clear();

        // Fase 1: cada maquina realiza a sua atuacao local.
        for (int i = 0; i < numMaquinas; ++i) { Maquina *maquina = maquinas[i];
            const std::string mensagem = maquina->atua(instante);

            if (!mensagem.empty()) {
                registaEvento(mensagem);
            }
        }

        // Fase 2: cada maquina tenta uma entrega.
        for (int i = 0; i < numMaquinas; ++i) { Maquina *maquina = maquinas[i];
            int linhaDestino = maquina->getLinha();
            int colunaDestino = maquina->getColuna();

            switch (maquina->getDirecao()) {
                case 'c':
                    --linhaDestino;
                    break;

                case 'b':
                    ++linhaDestino;
                    break;

                case 'e':
                    --colunaDestino;
                    break;

                case 'd':
                    ++colunaDestino;
                    break;

                default:
                    continue;
            }

            if (!posicaoValida(linhaDestino, colunaDestino)) {
                continue;
            }

            Maquina *destino = getMaquina(
                linhaDestino,
                colunaDestino
            );

            if (destino == nullptr) {
                continue;
            }

            if (maquina->tentaEntregar(*destino, instante)) {
                std::string mensagem = "Transferencia de ";

                mensagem += static_cast<char>(
                    'a' + maquina->getLinha()
                );

                mensagem += static_cast<char>(
                    'a' + maquina->getColuna()
                );

                mensagem += " para ";

                mensagem += static_cast<char>(
                    'a' + linhaDestino
                );

                mensagem += static_cast<char>(
                    'a' + colunaDestino
                );

                registaEvento(mensagem);
            }
        }

        mostra(ecra);
    }

    return true;
}