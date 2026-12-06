#include "Interpretador.h"
#include "Comandos.h"

#include <fstream>

#include <iostream>
#include <sstream>
#include <string>

Interpretador::Interpretador() {
    comandos = new Comando *[TOTAL_COMANDOS];
    numComandos = 0;

    comandos[numComandos++] = new ComandoFabrica();
    comandos[numComandos++] = new ComandoCarrega();
    comandos[numComandos++] = new ComandoLPosicao();
    comandos[numComandos++] = new ComandoFim();
    comandos[numComandos++] = new ComandoCompra();
    comandos[numComandos++] = new ComandoAjuda(*this);
    comandos[numComandos++] = new ComandoExecuta(*this);
    comandos[numComandos++] = new ComandoVende();
    comandos[numComandos++] = new ComandoRoda();
    comandos[numComandos++] = new ComandoEstado();
    comandos[numComandos++] = new ComandoAvanca();
    comandos[numComandos++] = new ComandoMelhora();
    comandos[numComandos++] = new ComandoContrata();
    comandos[numComandos++] = new ComandoAtribui();
    comandos[numComandos++] = new ComandoDespede();
    comandos[numComandos++] = new ComandoGrava();
    comandos[numComandos++] = new ComandoRecupera();
}

Interpretador::~Interpretador() {
    for (int i = 0; i < numComandos; ++i) {
        delete comandos[i];
    }
    delete[] comandos;
}

ResultadoComando Interpretador::processaLinha(
    const std::string &linha,
    Fabrica &fabrica,
    Ecra &ecra
) {
    std::istringstream entrada(linha);

    std::string nome;

    if (!(entrada >> nome)) {
        return ResultadoComando::Sucesso;
    }

    int numArgumentos = 0;
    std::string palavra;
    std::istringstream contagem(linha);
    contagem >> palavra;
    while (contagem >> palavra) {
        ++numArgumentos;
    }

    std::string *argumentos = nullptr;
    if (numArgumentos > 0) {
        argumentos = new std::string[numArgumentos];
        for (int i = 0; i < numArgumentos; ++i) {
            entrada >> argumentos[i];
        }
    }

    ResultadoComando resultado = ResultadoComando::Erro;
    bool encontrado = false;

    for (int i = 0; i < numComandos && !encontrado; ++i) {
        if (comandos[i]->getNome() == nome) {
            resultado = comandos[i]->executa(
                argumentos, numArgumentos, fabrica, ecra
            );
            encontrado = true;
        }
    }

    delete[] argumentos;

    if (!encontrado) {
        std::cout << "Comando desconhecido: " << nome << '\n';
    }

    return resultado;
}

bool Interpretador::mostraAjuda(const std::string &nome) const {
    if (nome.empty()) {
        std::cout << "Comandos registados:\n";

        for (int i = 0; i < numComandos; ++i) {
            std::istringstream textoAjuda(comandos[i]->getAjuda());

            std::string sintaxe;
            std::getline(textoAjuda, sintaxe);

            std::cout << sintaxe << '\n';
        }

        return true;
    }

    for (int i = 0; i < numComandos; ++i) {
        if (comandos[i]->getNome() == nome) {
            std::cout << comandos[i]->getAjuda();
            return true;
        }
    }

    std::cout
        << "Nao existe ajuda para o comando: "
        << nome
        << '\n';

    return false;
}

ResultadoComando Interpretador::executaFicheiro(
    const std::string &nomeFicheiro,
    Fabrica &fabrica,
    Ecra &ecra
) {
    if (ficheirosEmExecucao >= MAX_FICHEIROS_EM_EXECUCAO) {
        std::cout
            << "Limite de ficheiros em execucao atingido. "
            << "Verifica se existem chamadas circulares de executa.\n";

        return ResultadoComando::Erro;
    }

    std::ifstream ficheiro(nomeFicheiro);

    if (!ficheiro.is_open()) {
        std::cout
            << "Nao foi possivel abrir o ficheiro: "
            << nomeFicheiro
            << '\n';

        return ResultadoComando::Erro;
    }

    struct ControloExecucao {
        int &contador;

        explicit ControloExecucao(int &contador)
            : contador(contador) {
            ++contador;
        }

        ~ControloExecucao() {
            --contador;
        }
    };

    ControloExecucao controlo(ficheirosEmExecucao);

    std::string linha;
    std::size_t numeroLinha = 0;
    bool houveErros = false;

    while (std::getline(ficheiro, linha)) {
        ++numeroLinha;

        if (!linha.empty() && linha.back() == '\r') {
            linha.pop_back();
        }

        // Ignora linhas vazias ou compostas apenas por espacos.
        if (linha.find_first_not_of(" \t\r") == std::string::npos) {
            continue;
        }

        std::cout
            << '[' << nomeFicheiro << ':' << numeroLinha << "] "
            << linha
            << '\n';

        const ResultadoComando resultado =
            processaLinha(linha, fabrica, ecra);

        if (resultado == ResultadoComando::Terminar) {
            return ResultadoComando::Terminar;
        }

        if (resultado == ResultadoComando::Erro) {
            houveErros = true;

            std::cout
                << "Erro no ficheiro "
                << nomeFicheiro
                << ", linha "
                << numeroLinha
                << ".\n";
        }
    }

    if (ficheiro.bad()) {
        std::cout
            << "Ocorreu um erro de leitura no ficheiro: "
            << nomeFicheiro
            << '\n';

        return ResultadoComando::Erro;
    }

    if (houveErros) {
        std::cout
            << "Execucao do ficheiro concluida com erros: "
            << nomeFicheiro
            << '\n';

        return ResultadoComando::Erro;
    }

    std::cout
        << "Execucao do ficheiro concluida: "
        << nomeFicheiro
        << '\n';

    return ResultadoComando::Sucesso;
}