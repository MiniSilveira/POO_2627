#ifndef ITENS_H
#define ITENS_H

#include <string>

class Item {
public:
    virtual ~Item() = default;

    const std::string &getNome() const;
    char getSimbolo() const;
    int getValor() const;

    virtual bool eMateriaPrima() const;

protected:
    Item(const std::string &nome, char simbolo, int valor);

private:
    std::string nome;
    char simbolo;
    int valor;
};

class MateriaPrima : public Item {
public:
    bool eMateriaPrima() const override;

    virtual Item *refina() const = 0;

protected:
    MateriaPrima(
        const std::string &nome,
        char simbolo,
        int valor
    );
};

class Produto : public Item {
protected:
    Produto(
        const std::string &nome,
        char simbolo,
        int valor
    );
};

class MinerioFerro : public MateriaPrima {
public:
    MinerioFerro();
    Item *refina() const override;
};

class SilicioBruto : public MateriaPrima {
public:
    SilicioBruto();
    Item *refina() const override;
};

class Gelo : public MateriaPrima {
public:
    Gelo();
    Item *refina() const override;
};

class PlacaFerro : public Produto {
public:
    PlacaFerro();
};

class SilicioPuro : public Produto {
public:
    SilicioPuro();
};

class Agua : public Produto {
public:
    Agua();
};

class KitHabitat : public Produto {
public:
    KitHabitat();
};

#endif