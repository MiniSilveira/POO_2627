#include "Fabrica.h"
#include "Itens.h"
#include "Maquinas.h"
#include "Settings.h"
#include "Terreno.h"
#include <iostream>
#include <string>
#include <cstdlib>
#include <ctime>

namespace {
int falhas = 0;

void verificar(bool condicao, const std::string &descricao) {
    std::cout << (condicao ? "[OK] " : "[FALHOU] ") << descricao << '\n';
    if (!condicao) ++falhas;
}

bool inserir(Maquina &maquina, Item *item, int instante) {
    if (maquina.recebe(item, instante)) return true;
    delete item;
    return false;
}

class ItemTeste : public Item {
public:
    explicit ItemTeste(int &vivos)
        : Item("item de teste", 'x', 1), vivos(vivos) {
        ++vivos;
    }
    ~ItemTeste() override { --vivos; }

    Item *clone() const override {
        return new ItemTeste(vivos);
    }

private:
    int &vivos;
};

void testarFila() {
    Silo silo(0, 0, 'd');
    verificar(inserir(silo, new MinerioFerro(), 0), "Recebe minerio de ferro");
    verificar(inserir(silo, new SilicioBruto(), 0), "Recebe silicio bruto");
    verificar(inserir(silo, new Gelo(), 0), "Recebe gelo");
    verificar(inserir(silo, new PlacaFerro(), 0), "Recebe placa de ferro");
    verificar(inserir(silo, new SilicioPuro(), 0), "Recebe silicio puro");
    verificar(inserir(silo, new Agua(), 0), "Recebe agua");
    verificar(inserir(silo, new KitHabitat(), 0), "Recebe kit de habitat");
    verificar(silo.getNumeroItens() == 7, "Guarda os sete tipos de item");
    std::string ordem;
    while (silo.getNumeroItens() > 0) {
        Item *item = silo.retiraItem();
        if (item == nullptr) {
            verificar(false, "Contador e fila coerentes");
            break;
        }
        ordem += item->getSimbolo();
        delete item;
    }
    verificar(ordem == "fsgpiak", "Saida FIFO dos sete itens");
    verificar(silo.retiraItem() == nullptr, "Retirada de uma fila vazia");
    verificar(inserir(silo, new Gelo(), 1), "Reutilizacao depois de esvaziar");
}

void testarTransferencias() {
    Silo origem(0, 0, 'd');
    Transportador meio(0, 1, 'd');
    Silo destino(0, 2, 'd');
    Silo distante(2, 2, 'd');
    verificar(inserir(origem, new MinerioFerro(), 0), "Prepara a origem");
    verificar(!origem.tentaEntregar(meio, 0), "Nao entrega no instante de rececao");
    verificar(!origem.tentaEntregar(distante, 1), "Rejeita destino nao vizinho");
    verificar(origem.getNumeroItens() == 1, "Preserva item apos entrega rejeitada");
    verificar(origem.tentaEntregar(meio, 1), "Entrega ao transportador no instante 1");
    verificar(meio.getSimbolo() == 'f', "Transportador mostra o item");
    verificar(!meio.tentaEntregar(destino, 1), "Impede segunda deslocacao no instante 1");
    verificar(meio.tentaEntregar(destino, 2), "Entrega ao destino no instante 2");
    verificar(destino.getNumeroItens() == 1, "Destino guarda o item");
    verificar(meio.getSimbolo() == '>', "Transportador vazio volta a mostrar a seta");

    Silo bloqueado(1, 0, 'd');
    Transportador cheio(1, 1, 'd');
    verificar(inserir(bloqueado, new Gelo(), 0), "Prepara origem bloqueada");
    verificar(inserir(cheio, new Agua(), 0), "Preenche o destino");
    verificar(!bloqueado.tentaEntregar(cheio, 1), "Destino cheio bloqueia entrega");
    verificar(bloqueado.getNumeroItens() == 1, "Bloqueio nao elimina o item");
}

void testarDestruicaoEVenda() {
    int vivos = 0;
    {
        Silo silo(0, 0, 'd');
        Transportador transportador(0, 1, 'd');
        inserir(silo, new ItemTeste(vivos), 0);
        inserir(silo, new ItemTeste(vivos), 0);
        inserir(transportador, new ItemTeste(vivos), 0);
        verificar(vivos == 3, "Objetos de teste foram criados");
    }
    verificar(vivos == 0, "Destrutores libertam os itens guardados");

    {
        Fabrica fabrica;
        std::string erro;
        if (!fabrica.criar(5, 5)) {
            verificar(false, "Criacao da fabrica para testar venda");
            return;
        }
        int linha = -1;
        int coluna = -1;
        for (int l = 0; l < fabrica.getLinhas() && linha == -1; ++l) {
            for (int c = 0; c < fabrica.getColunas(); ++c) {
                if (fabrica.getTerreno(l, c).getTipo() != TipoTerreno::Cratera) {
                    linha = l;
                    coluna = c;
                    break;
                }
            }
        }
        if (!fabrica.comprar('s', linha, coluna, 'd', erro)) {
            verificar(false, "Compra do Silo para testar venda");
            return;
        }
        Maquina *silo = fabrica.getMaquina(linha, coluna);
        verificar(inserir(*silo, new ItemTeste(vivos), 0), "Coloca item no Silo comprado");
        verificar(fabrica.vender(linha, coluna, erro), "Vende Silo com conteudo");
        verificar(vivos == 0, "Venda do Silo destroi o item");
        if (!fabrica.comprar('t', linha, coluna, 'd', erro)) {
            verificar(false, "Compra de transportador para testar destruicao");
            return;
        }
        Maquina *transportador = fabrica.getMaquina(linha, coluna);
        verificar(inserir(*transportador, new ItemTeste(vivos), 0), "Deixa item na fabrica ao terminar");
    }
    verificar(vivos == 0, "Destruicao da fabrica liberta maquina e item");
}

void testarPerdas() {
    int vivos = 0;
    int perdas = 0;
    bool coerente = true;
    Terreno terreno;
    for (int i = 0; i < 100; ++i) {
        {
            Silo silo(0, 0, 'd');
            if (!inserir(silo, new ItemTeste(vivos), 0)) {
                coerente = false;
                continue;
            }
            const std::string evento = silo.atua(1, terreno);
            const bool perdeu = !evento.empty();
            if (perdeu) ++perdas;
            if (silo.getNumeroItens() != (perdeu ? 0u : 1u) ||
                vivos != (perdeu ? 0 : 1)) {
                coerente = false;
            }
        }
        if (vivos != 0) coerente = false;
    }
    verificar(coerente, "Perdas, contador, mensagens e destruicao coerentes");
    if (Settings::silo_prob_perda == 0)
        verificar(perdas == 0, "Probabilidade zero nao perde itens");
    if (Settings::silo_prob_perda == 100)
        verificar(perdas == 100, "Probabilidade cem perde sempre o item elegivel");
    std::cout << "Perdas observadas: " << perdas << "/100; configuracao: "
              << Settings::silo_prob_perda << "% (nao se exige uma contagem exata com 20%).\n";
}
    void testarOficina() {
    Oficina oficina(0, 0, 'd');
    Transportador destino(0, 1, 'd');
    Terreno terreno;

    MinerioFerro minerio;
    verificar(!oficina.aceita(minerio), "Oficina rejeita materia-prima");

    verificar(inserir(oficina, new PlacaFerro(), 0), "Aceita 1.a placa");
    verificar(inserir(oficina, new PlacaFerro(), 0), "Aceita 2.a placa");
    verificar(!inserir(oficina, new PlacaFerro(), 0), "Rejeita 3.a placa");
    verificar(inserir(oficina, new SilicioPuro(), 0), "Aceita silicio puro");
    verificar(!inserir(oficina, new SilicioPuro(), 0), "Rejeita 2.o silicio puro");
    verificar(inserir(oficina, new Agua(), 0), "Aceita agua e inicia producao");

    bool cedo = true;
    for (int i = 1; i <= 4; ++i) {
        if (!oficina.atua(i, terreno).empty()) cedo = false;
    }
    verificar(cedo, "Nao produz antes de 5 instantes");
    verificar(!oficina.atua(5, terreno).empty(), "Produz o kit no instante 5");
    verificar(oficina.itemParaEntregar(5) == nullptr, "Nao entrega no instante da producao");

    const Item *kit = oficina.itemParaEntregar(6);
    verificar(kit != nullptr && kit->getSimbolo() == 'k', "Kit disponivel no instante 6");
    verificar(!inserir(oficina, new Agua(), 6), "Nao aceita itens com kit por entregar");
    verificar(oficina.tentaEntregar(destino, 6), "Entrega o kit ao transportador");
    verificar(destino.getSimbolo() == 'k', "Transportador mostra o kit");
    verificar(inserir(oficina, new Agua(), 7), "Volta a aceitar depois da entrega");
}

void testarSiloVazio() {

    Terreno terreno;
    Silo silo(0, 0, 'd');

    verificar(silo.getNumeroItens() == 0, "Silo novo esta vazio");
    verificar(silo.consultaPrimeiro() == nullptr,
              "Consulta de Silo vazio devolve nulo");
    verificar(silo.itemParaEntregar(5) == nullptr,
              "Silo vazio nao tem item para entregar");
    verificar(silo.retiraItem() == nullptr,
              "Retirar de Silo vazio devolve nulo");
    verificar(silo.atua(5,terreno).empty(),
              "Atuar num Silo vazio nao faz nada");
    verificar(silo.getDescricao().find("vazio") != std::string::npos,
              "Descricao de Silo vazio indica vazio");

    Transportador destino(0, 1, 'd');

    verificar(!silo.tentaEntregar(destino, 5),
              "Silo vazio nao entrega ao vizinho");
    verificar(destino.getDescricao().find("vazio") != std::string::npos,
              "Destino continua vazio");
}

void testarCrescimentoEOrdemCircular() {
    Silo silo(0, 0, 'd');
    Item *esperados[7];

    for (int i = 0; i < 3; ++i) {
        esperados[i] = new MinerioFerro();
        silo.recebe(esperados[i], i);
    }

    verificar(silo.consultaPrimeiro() == esperados[0],
              "Primeiro item e o mais antigo");

    Item *retirado = silo.retiraItem();
    verificar(retirado == esperados[0], "Saida 1 respeita FIFO");
    delete retirado;

    retirado = silo.retiraItem();
    verificar(retirado == esperados[1], "Saida 2 respeita FIFO");
    delete retirado;

    // O inicio do array esta deslocado. Estes 4 itens forcam
    // a volta ao inicio e o crescimento do array.
    for (int i = 3; i < 7; ++i) {
        esperados[i] = new Gelo();
        silo.recebe(esperados[i], i);
    }

    verificar(silo.getNumeroItens() == 5,
              "Contador correto apos volta e crescimento");

    bool ordemCorreta = true;

    for (int i = 2; i < 7; ++i) {
        retirado = silo.retiraItem();

        if (retirado != esperados[i]) {
            ordemCorreta = false;
        }

        delete retirado;
    }

    verificar(ordemCorreta, "Ordem FIFO mantida apos volta e crescimento");
    verificar(silo.getNumeroItens() == 0, "Silo fica vazio no fim");
    verificar(silo.retiraItem() == nullptr,
              "Silo esvaziado devolve nulo");
}
}


int main() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    testarFila();
    testarTransferencias();
    testarDestruicaoEVenda();
    testarPerdas();
    testarSiloVazio();
    testarCrescimentoEOrdemCircular();
    testarOficina();

    std::cout << "\nFalhas detetadas: " << falhas << '\n';
    return falhas == 0 ? 0 : 1;
}
