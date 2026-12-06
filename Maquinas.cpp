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
      capacidade(0),
      inicio(0),
      numeroItens(0) {
}

Silo::~Silo() {
    for (std::size_t i = 0; i < numeroItens; ++i) {
        delete itens[(inicio + i) % capacidade];
    }
    delete[] itens;
    delete[] instantes;
}

void Silo::aumentaCapacidade() {
    std::size_t nova = (capacidade == 0) ? 4 : capacidade * 2;
    Item **novosItens = new Item *[nova];
    int *novosInstantes = new int[nova];

    for (std::size_t i = 0; i < numeroItens; ++i) {
        std::size_t pos = (inicio + i) % capacidade;
        novosItens[i] = itens[pos];
        novosInstantes[i] = instantes[pos];
    }

    delete[] itens;
    delete[] instantes;
    itens = novosItens;
    instantes = novosInstantes;
    capacidade = nova;
    inicio = 0;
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
    if (numeroItens == capacidade) {
        aumentaCapacidade();
    }
    std::size_t pos = (inicio + numeroItens) % capacidade;
    itens[pos] = item;
    instantes[pos] = instante;
    ++numeroItens;
    return true;
}

Item *Silo::itemParaEntregar(int instante) const {
    if (numeroItens == 0 || instante <= instantes[inicio]) {
        return nullptr;
    }
    return itens[inicio];
}

Item *Silo::retiraItem() {
    if (numeroItens == 0) {
        return nullptr;
    }
    Item *item = itens[inicio];
    itens[inicio] = nullptr;
    inicio = (inicio + 1) % capacidade;
    --numeroItens;
    if (numeroItens == 0) {
        inicio = 0;
    }
    return item;
}

const Item *Silo::consultaPrimeiro() const {
    if (numeroItens == 0) {
        return nullptr;
    }
    return itens[inicio];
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
            std::size_t pos = (inicio + i) % capacidade;
            texto
                << "  " << itens[pos]->getNome()
                << " [" << itens[pos]->getSimbolo() << "]"
                << " - valor: " << itens[pos]->getValor()
                << " - recebido no instante: " << instantes[pos]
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
    if (numeroItens == 0 || instantes[inicio] >= instante) {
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