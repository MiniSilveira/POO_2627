#include "Maquinas.h"
#include "Settings.h"
#include "Terreno.h"

#include <cstdlib>
#include <sstream>

// Perfuradora

Perfuradora::Perfuradora(int linha, int coluna, char direcao)
    : Maquina(linha, coluna, direcao, Settings::perfuradora_custo),
      item(nullptr),
      instanteProducao(-1),
      progresso(0),
      melhorias(0) {
}

Perfuradora::~Perfuradora() {
    delete item;
}

char Perfuradora::getSimbolo() const {
    return 'P';
}

std::string Perfuradora::getNome() const {
    return "perfuradora";
}

int Perfuradora::probabilidadePerda() const {
    const int probabilidade =
        Settings::perfuradora_prob_perda -
        melhorias * Settings::perfuradora_melhoria_reducao_prob;

    return probabilidade < 0 ? 0 : probabilidade;
}

Item *Perfuradora::itemParaEntregar(int instante) const {
    if (item == nullptr || instante <= instanteProducao) {
        return nullptr;
    }

    return item;
}

Item *Perfuradora::retiraItem() {
    Item *retirado = item;

    item = nullptr;
    instanteProducao = -1;

    return retirado;
}

std::string Perfuradora::atua(int instante, Terreno &terreno) {
    if (item != nullptr) {
        return "";
    }

    if (!terreno.eDeposito()) {
        progresso = 0;
        return "";
    }

    ++progresso;

    if (progresso < duracaoEfetiva(Settings::perfuradora_periodo)) {
        return "";
    }

    progresso = 0;

    Item *extraido = nullptr;

    switch (terreno.getTipo()) {
        case TipoTerreno::DepositoFerro:
            extraido = new MinerioFerro();
            break;
        case TipoTerreno::DepositoSilicio:
            extraido = new SilicioBruto();
            break;
        case TipoTerreno::DepositoGelo:
            extraido = new Gelo();
            break;
        default:
            return "";
    }

    terreno.retiraUnidade();
    const bool esgotado = !terreno.eDeposito();

    std::ostringstream mensagem;

    if (std::rand() % 100 < probabilidadePerda()) {
        mensagem << "Perfuradora " << getPosicaoTexto() << ": "
                 << extraido->getNome() << " perdeu-se na extracao";
        delete extraido;
    } else {
        item = extraido;
        instanteProducao = instante;
        mensagem << "Perfuradora " << getPosicaoTexto()
                 << " extraiu " << item->getNome();
    }

    if (esgotado) {
        mensagem << "; deposito esgotado em " << getPosicaoTexto();
    }

    return mensagem.str();
}

std::string Perfuradora::getDescricao() const {
    std::ostringstream texto;

    texto
        << "Tipo: " << getNome() << '\n'
        << "Posicao: " << getPosicaoTexto() << '\n'
        << "Direcao: " << getDirecao() << '\n'
        << "Custo de compra: " << getCusto() << '\n';

    if (item == nullptr) {
        texto << "Conteudo: vazio\n";
    } else {
        texto << "Conteudo: " << item->getNome()
              << " [" << item->getSimbolo() << "]\n"
              << "Valor: " << item->getValor() << '\n'
              << "Extraido no instante: " << instanteProducao << '\n';
    }

    texto
        << "Progresso da extracao: " << progresso << "/"
        << duracaoEfetiva(Settings::perfuradora_periodo) << '\n'
        << "Probabilidade de perda: " << probabilidadePerda() << "%\n"
        << "Melhorias: " << melhorias << '\n';

    return texto.str();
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

Refinaria::Refinaria(int linha, int coluna, char direcao)
    : Maquina(linha, coluna, direcao, Settings::refinaria_custo),
      entrada(nullptr),
      produto(nullptr),
      instanteRececao(-1),
      instanteProducao(-1),
      progresso(0) {
}

Refinaria::~Refinaria() {
    delete entrada;
    delete produto;
}

char Refinaria::getSimbolo() const {
    return 'R';
}

std::string Refinaria::getNome() const {
    return "refinaria";
}

bool Refinaria::aceita(const Item &item) const {
    return item.eMateriaPrima() && entrada == nullptr && produto == nullptr;
}

bool Refinaria::recebe(Item *novoItem, int instante) {
    if (novoItem == nullptr || instante < 0 || !aceita(*novoItem)) {
        return false;
    }

    // aceita() garante que e uma materia-prima.
    entrada = static_cast<MateriaPrima *>(novoItem);
    instanteRececao = instante;
    progresso = 0;

    return true;
}

Item *Refinaria::itemParaEntregar(int instante) const {
    if (produto == nullptr || instante <= instanteProducao) {
        return nullptr;
    }

    return produto;
}

Item *Refinaria::retiraItem() {
    Item *retirado = produto;

    produto = nullptr;
    instanteProducao = -1;

    return retirado;
}

std::string Refinaria::atua(int instante, Terreno &) {
    if (entrada == nullptr || instante <= instanteRececao) {
        return "";
    }

    ++progresso;

    if (progresso < duracaoEfetiva(Settings::refinaria_duracao)) {
        return "";
    }

    produto = entrada->refina();
    delete entrada;
    entrada = nullptr;

    instanteProducao = instante;
    progresso = 0;

    return "Refinaria " + getPosicaoTexto() +
           " produziu " + produto->getNome();
}

std::string Refinaria::getDescricao() const {
    std::ostringstream texto;

    texto
        << "Tipo: " << getNome() << '\n'
        << "Posicao: " << getPosicaoTexto() << '\n'
        << "Direcao: " << getDirecao() << '\n'
        << "Custo de compra: " << getCusto() << '\n';

    if (entrada != nullptr) {
        texto << "Em transformacao: " << entrada->getNome()
              << " (" << progresso << "/"
              << duracaoEfetiva(Settings::refinaria_duracao) << ")\n";
    } else if (produto != nullptr) {
        texto << "Produto por entregar: " << produto->getNome()
              << " [" << produto->getSimbolo() << "]\n";
    } else {
        texto << "Conteudo: vazio\n";
    }

    return texto.str();
}

// Oficina

Lancador::Lancador(int linha, int coluna, char direcao)
    : Maquina(linha, coluna, direcao, Settings::lancador_custo),
      item(nullptr),
      lancado(nullptr),
      instanteRececao(-1),
      ultimoLancamento(-Settings::lancador_recarga),
      melhorias(0) {
}

Lancador::~Lancador() {
    delete item;
    delete lancado;
}

char Lancador::getSimbolo() const {
    return 'L';
}

std::string Lancador::getNome() const {
    return "lancador";
}

int Lancador::probabilidadePerda() const {
    const int probabilidade =
        Settings::lancador_prob_perda -
        melhorias * Settings::lancador_melhoria_reducao_prob;

    return probabilidade < 0 ? 0 : probabilidade;
}

bool Lancador::aceita(const Item &) const {
    return item == nullptr;
}

bool Lancador::recebe(Item *novoItem, int instante) {
    if (novoItem == nullptr || instante < 0 || !aceita(*novoItem)) {
        return false;
    }

    item = novoItem;
    instanteRececao = instante;

    return true;
}

Item *Lancador::recolheLancado() {
    Item *entregue = lancado;
    lancado = nullptr;
    return entregue;
}

std::string Lancador::atua(int instante, Terreno &) {
    if (item == nullptr || instante <= instanteRececao) {
        return "";
    }

    if (instante - ultimoLancamento <
        duracaoEfetiva(Settings::lancador_recarga)) {
        return "";
    }

    Item *disparado = item;
    item = nullptr;
    ultimoLancamento = instante;

    if (std::rand() % 100 < probabilidadePerda()) {
        std::string mensagem = "Lancador " + getPosicaoTexto() + ": " +
                               disparado->getNome() +
                               " perdeu-se no lancamento";
        delete disparado;
        return mensagem;
    }

    lancado = disparado;
    return "";
}

std::string Lancador::getDescricao() const {
    std::ostringstream texto;

    texto
        << "Tipo: " << getNome() << '\n'
        << "Posicao: " << getPosicaoTexto() << '\n'
        << "Direcao: " << getDirecao() << " (irrelevante)\n"
        << "Custo de compra: " << getCusto() << '\n';

    if (item == nullptr) {
        texto << "Conteudo: vazio\n";
    } else {
        texto << "Item por lancar: " << item->getNome()
              << " [" << item->getSimbolo() << "]\n";
    }

    texto
        << "Recarga: " << duracaoEfetiva(Settings::lancador_recarga)
        << " instantes\n"
        << "Probabilidade de perda: " << probabilidadePerda() << "%\n"
        << "Melhorias: " << melhorias << '\n';

    return texto.str();
}

// --------------------------------------------------
// Silo
// --------------------------------------------------

Silo::Silo(int linha, int coluna, char direcao)
    : Maquina(linha, coluna, direcao, Settings::silo_custo),
      itens(nullptr),
      instantes(nullptr),
      numeroItens(0),
      melhorias(0) {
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
    << probabilidadePerda()
    << "% por instante.\n";
    texto << "Melhorias: " << melhorias << '\n';

    return texto.str();
}

std::string Silo::atua(int instante, Terreno &) {
    if (numeroItens == 0 || instantes[0] >= instante) {
        return "";
    }

    if (std::rand() % 100 >= probabilidadePerda()) {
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

Oficina::Oficina(int linha, int coluna, char direcao)
    : Maquina(linha, coluna, direcao, Settings::oficina_custo),
      aProduzir(false),
      produto(nullptr),
      instanteProducao(-1),
      progresso(0),
      melhorias(0) {
}

Oficina::~Oficina() {
    for (Item *ingrediente : ingredientes) {
        delete ingrediente;
    }

    delete produto;
}

char Oficina::getSimbolo() const {
    return 'O';
}

std::string Oficina::getNome() const {
    return "oficina";
}

int Oficina::quantidadeNaReceita(char simbolo) {
    switch (simbolo) {
        case 'p': return Settings::oficina_receita_placas_ferro;
        case 'i': return Settings::oficina_receita_silicio_puro;
        case 'a': return Settings::oficina_receita_agua;
        default: return 0;
    }
}

int Oficina::quantidadeDe(char simbolo) const {
    int total = 0;

    for (const Item *ingrediente : ingredientes) {
        if (ingrediente->getSimbolo() == simbolo) {
            ++total;
        }
    }

    return total;
}

int Oficina::duracaoBase() const {
    return Settings::oficina_duracao -
           melhorias * Settings::oficina_melhoria_reducao_duracao;
}

bool Oficina::aceita(const Item &item) const {
    if (produto != nullptr) {
        return false;
    }

    const char simbolo = item.getSimbolo();

    return quantidadeDe(simbolo) < quantidadeNaReceita(simbolo);
}

void Oficina::iniciaProducaoSePossivel() {
    if (aProduzir || produto != nullptr) {
        return;
    }

    const char receita[] = {'p', 'i', 'a'};

    for (char simbolo : receita) {
        if (quantidadeDe(simbolo) < quantidadeNaReceita(simbolo)) {
            return;
        }
    }

    for (Item *ingrediente : ingredientes) {
        delete ingrediente;
    }

    ingredientes.clear();
    aProduzir = true;
    progresso = 0;
}

bool Oficina::recebe(Item *novoItem, int instante) {
    if (novoItem == nullptr || instante < 0 || !aceita(*novoItem)) {
        return false;
    }

    ingredientes.push_back(novoItem);
    iniciaProducaoSePossivel();

    return true;
}

Item *Oficina::itemParaEntregar(int instante) const {
    if (produto == nullptr || instante <= instanteProducao) {
        return nullptr;
    }

    return produto;
}

Item *Oficina::retiraItem() {
    Item *retirado = produto;

    produto = nullptr;
    instanteProducao = -1;

    iniciaProducaoSePossivel();

    return retirado;
}

std::string Oficina::atua(int instante, Terreno &) {
    if (!aProduzir) {
        return "";
    }

    ++progresso;

    if (progresso < duracaoEfetiva(duracaoBase())) {
        return "";
    }

    produto = new KitHabitat();
    aProduzir = false;
    progresso = 0;
    instanteProducao = instante;

    return "Oficina " + getPosicaoTexto() +
           " produziu " + produto->getNome();
}

std::string Oficina::getDescricao() const {
    std::ostringstream texto;

    texto
        << "Tipo: " << getNome() << '\n'
        << "Posicao: " << getPosicaoTexto() << '\n'
        << "Direcao: " << getDirecao() << '\n'
        << "Custo de compra: " << getCusto() << '\n'
        << "Ingredientes guardados: "
        << "placas " << quantidadeDe('p') << "/" << quantidadeNaReceita('p')
        << ", silicio puro " << quantidadeDe('i') << "/" << quantidadeNaReceita('i')
        << ", agua " << quantidadeDe('a') << "/" << quantidadeNaReceita('a')
        << '\n';

    if (aProduzir) {
        texto << "A produzir: " << progresso << "/"
              << duracaoEfetiva(duracaoBase()) << " instantes\n";
    } else if (produto != nullptr) {
        texto << "Produto por entregar: " << produto->getNome()
              << " [" << produto->getSimbolo() << "]\n";
    } else {
        texto << "Estado: a aguardar ingredientes\n";
    }

    texto << "Melhorias: " << melhorias << '\n';

    return texto.str();
}
int Silo::probabilidadePerda() const {
    const int probabilidade =
        Settings::silo_prob_perda -
        melhorias * Settings::silo_melhoria_reducao_prob;

    return probabilidade < 0 ? 0 : probabilidade;
}

bool Silo::podeMelhorar() const {
    return probabilidadePerda() > 0;
}

int Silo::custoMelhoria() const {
    return Settings::silo_melhoria_custo;
}

void Silo::melhora() {
    ++melhorias;
}

bool Perfuradora::podeMelhorar() const {
    return probabilidadePerda() > 0;
}

int Perfuradora::custoMelhoria() const {
    return Settings::perfuradora_melhoria_custo;
}

void Perfuradora::melhora() {
    ++melhorias;
}

bool Lancador::podeMelhorar() const {
    return probabilidadePerda() > 0;
}

int Lancador::custoMelhoria() const {
    return Settings::lancador_melhoria_custo;
}

void Lancador::melhora() {
    ++melhorias;
}

bool Oficina::podeMelhorar() const {
    return melhorias < Settings::oficina_melhoria_max;
}

int Oficina::custoMelhoria() const {
    return Settings::oficina_melhoria_custo;
}

void Oficina::melhora() {
    ++melhorias;
}

Maquina *Perfuradora::clone() const {
    Perfuradora *copia = new Perfuradora(getLinha(), getColuna(), getDirecao());
    copia->item = item != nullptr ? item->clone() : nullptr;
    copia->instanteProducao = instanteProducao;
    copia->progresso = progresso;
    copia->melhorias = melhorias;
    return copia;
}

Maquina *Transportador::clone() const {
    Transportador *copia = new Transportador(getLinha(), getColuna(), getDirecao());
    copia->item = item != nullptr ? item->clone() : nullptr;
    copia->instanteRececao = instanteRececao;
    return copia;
}

Maquina *Refinaria::clone() const {
    Refinaria *copia = new Refinaria(getLinha(), getColuna(), getDirecao());
    copia->entrada = entrada != nullptr
        ? static_cast<MateriaPrima *>(entrada->clone())
        : nullptr;
    copia->produto = produto != nullptr ? produto->clone() : nullptr;
    copia->instanteRececao = instanteRececao;
    copia->instanteProducao = instanteProducao;
    copia->progresso = progresso;
    return copia;
}

Maquina *Oficina::clone() const {
    Oficina *copia = new Oficina(getLinha(), getColuna(), getDirecao());
    for (std::size_t i = 0; i < ingredientes.size(); ++i) {
        copia->ingredientes.push_back(ingredientes[i]->clone());
    }
    copia->aProduzir = aProduzir;
    copia->produto = produto != nullptr ? produto->clone() : nullptr;
    copia->instanteProducao = instanteProducao;
    copia->progresso = progresso;
    copia->melhorias = melhorias;
    return copia;
}

Maquina *Silo::clone() const {
    Silo *copia = new Silo(getLinha(), getColuna(), getDirecao());
    for (std::size_t i = 0; i < numeroItens; ++i) {
        copia->recebe(itens[i]->clone(), instantes[i]);
    }
    copia->melhorias = melhorias;
    return copia;
}

Maquina *Lancador::clone() const {
    Lancador *copia = new Lancador(getLinha(), getColuna(), getDirecao());
    copia->item = item != nullptr ? item->clone() : nullptr;
    copia->lancado = lancado != nullptr ? lancado->clone() : nullptr;
    copia->instanteRececao = instanteRececao;
    copia->ultimoLancamento = ultimoLancamento;
    copia->melhorias = melhorias;
    return copia;
}