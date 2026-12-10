#include "shop.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>

namespace {
    struct Row {
        int lineNo;
        std::vector<std::string> fields;
    };

    std::vector<Row> readRows(const std::string &path, std::vector<std::string> &warnings) {
        std::vector<Row> rows;
        std::ifstream in(path);
        if (!in) {
            warnings.push_back("Nie znaleziono pliku: " + path);
            return rows;
        }
        std::string line;
        int lineNo = 0;
        while (std::getline(in, line)) {
            lineNo++;
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty() || line[0] == '#') continue;
            rows.push_back({lineNo, split(line)});
        }
        return rows;
    }

    std::string badRow(const std::string &file, const Row &row, const std::string &reason) {
        return file + ":" + std::to_string(row.lineNo) + " - " + reason + ", wiersz pominięty";
    }
}


Product *Shop::findProduct(int id) const {
    for (const auto &p: products)
        if (p->getId() == id) return p.get();
    return nullptr;
}

const Customer *Shop::findCustomer(int id) const {
    for (const Customer &c: customers)
        if (c.getId() == id) return &c;
    return nullptr;
}

Order *Shop::findOrder(int id) {
    for (Order &o: orders)
        if (o.getId() == id) return &o;
    return nullptr;
}

int Shop::nextProductId() const {
    int maxId = 0;
    for (const auto &p: products) maxId = std::max(maxId, p->getId());
    return maxId + 1;
}

int Shop::nextCustomerId() const {
    int maxId = 0;
    for (const Customer &c: customers) maxId = std::max(maxId, c.getId());
    return maxId + 1;
}

int Shop::nextOrderId() const {
    int maxId = 0;
    for (const Order &o: orders) maxId = std::max(maxId, o.getId());
    return maxId + 1;
}


std::vector<std::string> Shop::load() {
    std::vector<std::string> warnings;
    products.clear();
    customers.clear();
    orders.clear();

    for (const Row &row: readRows(dir + "products.txt.txt", warnings)) {
        const auto &f = row.fields;
        int id = 0, stock = 0, field1 = 0, field2 = 0;
        double price = 0;
        if (f.size() != 7 || !parseInt(f[1], id) || !parseDouble(f[3], price) ||
            !parseInt(f[4], stock) || !parseInt(f[5], field1) || !parseInt(f[6], field2)) {
            warnings.push_back(badRow("products.txt.txt", row, "zła liczba kolumn albo to nie jest liczba"));
            continue;
        }
        std::unique_ptr<Product> product = createProduct(f[0], id, f[2], price, stock, field1, field2);
        if (!product) {
            warnings.push_back(badRow("products.txt.txt", row, "nieznany typ albo niepoprawne wartości"));
            continue;
        }
        if (findProduct(id)) {
            warnings.push_back(badRow("products.txt.txt", row, "duplikat ID"));
            continue;
        }
        products.push_back(std::move(product));
    }

    for (const Row &row: readRows(dir + "customers.txt", warnings)) {
        const auto &f = row.fields;
        int id = 0, discount = 0;
        if (f.size() != 4 || !parseInt(f[0], id) || !parseInt(f[3], discount) ||
            id <= 0 || discount < 0 || discount > 50 || !validText(f[1]) || !validText(f[2])) {
            warnings.push_back(badRow("customers.txt", row, "niepoprawne dane"));
            continue;
        }
        if (findCustomer(id)) {
            warnings.push_back(badRow("customers.txt", row, "duplikat ID"));
            continue;
        }
        customers.push_back(Customer(id, f[1], f[2], discount));
    }

    for (const Row &row: readRows(dir + "orders.txt", warnings)) {
        const auto &f = row.fields;
        int orderId = 0, customerId = 0, productId = 0, quantity = 0;
        double unitPrice = 0;
        if (f.size() != 6 || !parseInt(f[0], orderId) || !parseInt(f[1], customerId) ||
            !parseInt(f[3], productId) || !parseInt(f[4], quantity) || !parseDouble(f[5], unitPrice) ||
            orderId <= 0 || quantity <= 0 || unitPrice < 0) {
            warnings.push_back(badRow("orders.txt", row, "niepoprawne dane"));
            continue;
        }
        Order *order = findOrder(orderId);
        if (!order) {
            orders.push_back(Order(orderId, customerId, f[2]));
            order = &orders.back();
        }
        order->addLine(productId, quantity, unitPrice);
    }
    return warnings;
}

bool Shop::save() const {
    std::ofstream productsFile(dir + "products.txt.txt");
    std::ofstream customersFile(dir + "customers.txt");
    std::ofstream ordersFile(dir + "orders.txt");
    if (!productsFile || !customersFile || !ordersFile) return false;

    productsFile << "# TYP;id;nazwa;cena;stan;pole1;pole2\n"
            "# PROTEIN:    pole1 = waga opakowania w g,  pole2 = porcja w g\n"
            "# VITAMIN:    pole1 = tabletek w opakowaniu, pole2 = tabletek na porcję\n"
            "# PREWORKOUT: pole1 = porcji w opakowaniu,   pole2 = kofeina w mg na porcję\n";
    for (const auto &p: products) productsFile << p->toFile() << '\n';

    customersFile << "# id;imie;nazwisko;rabat_procent\n";
    for (const Customer &c: customers) customersFile << c.toFile() << '\n';

    ordersFile << "# id_zamowienia;id_klienta;data;id_produktu;ilosc;cena_sztuki\n";
    for (const Order &order: orders)
        for (const Order::Line &line: order.getLines())
            ordersFile << order.getId() << ';' << order.getCustomerId() << ';' << order.getDate() << ';'
                    << line.productId << ';' << line.quantity << ';' << number(line.unitPrice) << '\n';

    return productsFile.good() && customersFile.good() && ordersFile.good();
}

void Shop::backupFiles() const {
    for (const char *name: {"products.txt.txt", "customers.txt", "orders.txt"}) {
        std::error_code ignored;
        std::filesystem::copy_file(dir + name, dir + name + ".bak",
                                   std::filesystem::copy_options::overwrite_existing, ignored);
    }
}


TextTable Shop::productRows() const {
    TextTable rows;
    rows.push_back({"ID", "Typ", "Nazwa", "Cena", "Stan", "Za porcję", "Uwagi"});
    for (const auto &p: products) {
        rows.push_back({
            std::to_string(p->getId()), p->typeName(), p->getName(), money(p->getPrice()),
            std::to_string(p->getStock()), money(p->pricePerServing()), p->warning()
        });
    }
    return rows;
}

TextTable Shop::customerRows() const {
    TextTable rows;
    rows.push_back({"ID", "Klient", "Rabat"});
    for (const Customer &c: customers)
        rows.push_back({std::to_string(c.getId()), c.fullName(), std::to_string(c.getDiscountPercent()) + "%"});
    return rows;
}

TextTable Shop::orderRows() const {
    TextTable rows;
    rows.push_back({"Nr", "Data", "Klient", "Pozycji", "Suma"});
    for (const Order &o: orders) {
        const Customer *c = findCustomer(o.getCustomerId());
        rows.push_back({
            std::to_string(o.getId()), o.getDate(), c ? c->fullName() : "(nieznany klient)",
            std::to_string(o.getLines().size()), money(o.total())
        });
    }
    return rows;
}


void Shop::addProduct(std::unique_ptr<Product> product) {
    products.push_back(std::move(product));
}

int Shop::addCustomer(const std::string &name, const std::string &surname, int discountPercent) {
    int id = nextCustomerId();
    customers.push_back(Customer(id, name, surname, discountPercent));
    return id;
}

bool Shop::restock(int productId, int quantity) {
    Product *product = findProduct(productId);
    if (!product || quantity <= 0) return false;
    product->addToStock(quantity);
    return true;
}

bool Shop::placeOrder(int customerId, const std::map<int, int> &cart, std::string &message) {
    const Customer *customer = findCustomer(customerId);
    if (!customer) {
        message = "Nie ma klienta o ID " + std::to_string(customerId);
        return false;
    }
    if (cart.empty()) {
        message = "Koszyk jest pusty";
        return false;
    }

    for (const auto &item: cart) {
        const Product *product = findProduct(item.first);
        if (!product) {
            message = "Nie ma produktu o ID " + std::to_string(item.first);
            return false;
        }
        if (item.second <= 0) {
            message = "Ilość musi być dodatnia (produkt " + std::to_string(item.first) + ")";
            return false;
        }
        if (item.second > product->getStock()) {
            message = "Za mało towaru: " + product->getName() + " (na stanie " +
                      std::to_string(product->getStock()) + ")";
            return false;
        }
    }


    Order order(nextOrderId(), customerId, today());
    for (const auto &item: cart) {
        Product *product = findProduct(item.first);
        double unitPrice = std::round(product->getPrice() * (100 - customer->getDiscountPercent())) / 100;
        product->takeFromStock(item.second);
        order.addLine(item.first, item.second, unitPrice);
    }
    message = "Zamówienie nr " + std::to_string(order.getId()) + " złożone. Do zapłaty: " + money(order.total());
    orders.push_back(order);
    return true;
}

bool Shop::writeReport(const std::string &path) const {
    std::ofstream out(path);
    if (!out) return false;

    double revenue = 0;
    std::map<int, std::pair<int, double> > sold;
    for (const Order &order: orders) {
        revenue += order.total();
        for (const Order::Line &line: order.getLines()) {
            sold[line.productId].first += line.quantity;
            sold[line.productId].second += line.value();
        }
    }

    out << "RAPORT SPRZEDAŻY, " << today() << "\n\n";
    out << "Liczba zamówień: " << orders.size() << '\n';
    out << "Przychód razem:  " << money(revenue) << "\n\n";

    out << "SPRZEDAŻ WEDŁUG PRODUKTÓW\n";
    TextTable soldTable;
    soldTable.push_back({"Produkt", "Sprzedano szt.", "Przychód"});
    for (const auto &entry: sold) {
        const Product *p = findProduct(entry.first);
        soldTable.push_back({
            p ? p->getName() : "(usunięty produkt)",
            std::to_string(entry.second.first), money(entry.second.second)
        });
    }
    out << formatTable(soldTable) << '\n';

    out << "NISKI STAN MAGAZYNU (mniej niż 10 szt.)\n";
    TextTable lowTable;
    lowTable.push_back({"ID", "Produkt", "Stan"});
    for (const auto &p: products)
        if (p->getStock() < 10)
            lowTable.push_back({std::to_string(p->getId()), p->getName(), std::to_string(p->getStock())});
    out << (lowTable.size() > 1 ? formatTable(lowTable) : "brak\n");

    return out.good();
}
