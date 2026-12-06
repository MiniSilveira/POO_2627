#include "Maquinas.h"
#include "Settings.h"

#include <cstdlib>
#include <sstream>

// Perfuradora

Perfuradora::Perfuradora(int linha, int coluna, char direcao)
    : Maquina(linha, coluna, direcao, Settings::perfuradora_custo) {
}

char Perfuradora::getSimbolo() const {
    return 'P';
}

std::string Perfuradora::getNome() const {
    return "perfuradora";
}

// Transportador

// --------------------------------------------------
// Transportador
// --------------------------------------------------

Transportador::Transportador(
    int linha,
    int coluna,
    char direcao
)
    : Maquina(
        linha,
        coluna,
        direcao,
        Settings::transportador_custo
    ),
      item(nullptr),
      instanteRececao(-1) {
}

Transportador::~Transportador() {
    delete item;
}

char Transportador::getSimbolo() const {
    if (item != nullptr) {
        return item->getSimbolo();
    }

    switch (getDirecao()) {
        case 'c': return '^';
        case 'b': return 'v';
        case 'e': return '<';
        case 'd': return '>';
        default: return '?';
    }
}

std::string Transportador::getNome() const {
    return "transportador";
}

bool Transportador::aceita(const Item &) const {
    return item == nullptr;
}

bool Transportador::recebe(Item *novoItem, int instante) {
    if (novoItem == nullptr ||
        instante < 0 ||
        !aceita(*novoItem)) {
        return false;
    }

    item = novoItem;
    instanteRececao = instante;

    return true;
}

Item *Transportador::itemParaEntregar(int instante) const {
    if (item == nullptr || instante <= instanteRececao) {
        return nullptr;
    }

    return item;
}

Item *Transportador::retiraItem() {
    Item *retirado = item;

    item = nullptr;
    instanteRececao = -1;

    return retirado;
}

std::string Transportador::getDescricao() const {
    std::ostringstream texto;

    texto
        << "Tipo: " << getNome() << '\n'
        << "Posicao: "
        << static_cast<char>('a' + getLinha())
        << static_cast<char>('a' + getColuna())
        << '\n'
        << "Direcao: " << getDirecao() << '\n'
        << "Custo de compra: " << getCusto() << '\n';

    if (item == nullptr) {
        texto << "Conteudo: vazio\n";
    } else {
        texto
            << "Conteudo: " << item->getNome()
            << " [" << item->getSimbolo() << "]\n"
            << "Valor: " << item->getValor() << '\n'
            << "Instante de rececao: " << instanteRececao << '\n';
    }

    return texto.str();
}

// Refinaria

Refinaria::Refinaria(int linha, int coluna, char direcao)
    : Maquina(linha, coluna, direcao, Settings::refinaria_custo) {
}

char Refinaria::getSimbolo() const {
    return 'R';
}

std::string Refinaria::getNome() const {
    return "refinaria";
}

// Oficina

Oficina::Oficina(int linha, int coluna, char direcao)
    : Maquina(linha, coluna, direcao, Settings::oficina_custo) {
}

char Oficina::getSimbolo() const {
    return 'O';
}

std::string Oficina::getNome() const {
    return "oficina";
}

// --------------------------------------------------
// Silo
// --------------------------------------------------

Silo::Silo(int linha, int coluna, char direcao)
    : Maquina(linha, coluna, direcao, Settings::silo_custo),
      itens(nullptr),
      instantes(nullptr),
      numeroItens(0) {
}

Silo::~Silo() {
    for (std::size_t i = 0; i < numeroItens; ++i) {
        delete itens[i];
    }
    delete[] itens;
    delete[] instantes;
}

char Silo::getSimbolo() const {
    return 'S';
}

std::string Silo::getNome() const {
    return "silo";
}

bool Silo::aceita(const Item &) const {
    return true;
}
bool Silo::recebe(Item *item, int instante) {
    if (item == nullptr || instante < 0) {
        return false;
    }

    Item **novosItens = new Item *[numeroItens + 1];
    int *novosInstantes = new int[numeroItens + 1];

    for (std::size_t i = 0; i < numeroItens; ++i) {
        novosItens[i] = itens[i];
        novosInstantes[i] = instantes[i];
    }

    novosItens[numeroItens] = item;
    novosInstantes[numeroItens] = instante;

    delete[] itens;
    delete[] instantes;

    itens = novosItens;
    instantes = novosInstantes;
    ++numeroItens;

    return true;
}

Item *Silo::retiraItem() {
    if (numeroItens == 0) {
        return nullptr;
    }

    Item *retirado = itens[0];

    if (numeroItens == 1) {
        delete[] itens;
        delete[] instantes;
        itens = nullptr;
        instantes = nullptr;
        numeroItens = 0;
        return retirado;
    }

    Item **novosItens = new Item *[numeroItens - 1];
    int *novosInstantes = new int[numeroItens - 1];

    for (std::size_t i = 1; i < numeroItens; ++i) {
        novosItens[i - 1] = itens[i];
        novosInstantes[i - 1] = instantes[i];
    }

    delete[] itens;
    delete[] instantes;

    itens = novosItens;
    instantes = novosInstantes;
    --numeroItens;

    return retirado;
}

Item *Silo::itemParaEntregar(int instante) const {
    if (numeroItens == 0 || instante <= instantes[0]) {
        return nullptr;
    }
    return itens[0];
}

const Item *Silo::consultaPrimeiro() const {
    return numeroItens == 0 ? nullptr : itens[0];
}

std::size_t Silo::getNumeroItens() const {
    return numeroItens;
}

std::string Silo::getDescricao() const {
    std::ostringstream texto;

    texto
        << "Tipo: " << getNome() << '\n'
        << "Posicao: "
        << static_cast<char>('a' + getLinha())
        << static_cast<char>('a' + getColuna())
        << '\n'
        << "Direcao: " << getDirecao() << '\n'
        << "Custo de compra: " << getCusto() << '\n'
        << "Numero de itens: " << numeroItens << '\n';

    if (numeroItens == 0) {
        texto << "Conteudo: vazio\n";
    } else {
        texto << "Conteudo, do mais antigo para o mais recente:\n";

        for (std::size_t i = 0; i < numeroItens; ++i) {
            texto
                << "  " << itens[i]->getNome()
                << " [" << itens[i]->getSimbolo() << "]"
                << " - valor: " << itens[i]->getValor()
                << " - recebido no instante: " << instantes[i]
                << '\n';
        }
    }


    texto
    << "Probabilidade de perda: "
    << Settings::silo_prob_perda
    << "% por instante.\n";

    return texto.str();
}

std::string Silo::atua(int instante) {
    if (numeroItens == 0 || instantes[0] >= instante) {
        return "";
    }

    if (std::rand() % 100 >= Settings::silo_prob_perda) {
        return "";
    }

    Item *perdido = retiraItem();

    std::ostringstream mensagem;

    mensagem
        << "Perda de " << perdido->getNome()
        << " no Silo "
        << static_cast<char>('a' + getLinha())
        << static_cast<char>('a' + getColuna());

    delete perdido;

    return mensagem.str();
}

// Lancador

Lancador::Lancador(int linha, int coluna, char direcao)
    : Maquina(linha, coluna, direcao, Settings::lancador_custo) {
}

char Lancador::getSimbolo() const {
    return 'L';
}

std::string Lancador::getNome() const {
    return "lancador";
}