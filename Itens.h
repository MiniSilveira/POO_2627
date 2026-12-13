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

    virtual Item *clone() const = 0;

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
    Item *clone() const override;
    Item *refina() const override;
};

class SilicioBruto : public MateriaPrima {
public:
    SilicioBruto();
    Item *clone() const override;
    Item *refina() const override;
};

class Gelo : public MateriaPrima {
public:
    Gelo();
    Item *clone() const override;
    Item *refina() const override;
};

class PlacaFerro : public Produto {
public:
    PlacaFerro();
    Item *clone() const override;
};

class SilicioPuro : public Produto {
public:
    SilicioPuro();
    Item *clone() const override;
};

class Agua : public Produto {
public:
    Agua();
    Item *clone() const override;
};

class KitHabitat : public Produto {
public:
    KitHabitat();
    Item *clone() const override;
};

#endif