#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

#include "shop.h"
#include "table.h"
#include "utils.h"


std::string readLine(const std::string &prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        std::cout << "\nKoniec wejścia.\n";
        std::exit(0);
    }
    return line;
}

int readInt(const std::string &prompt) {
    int value = 0;
    while (!parseInt(readLine(prompt), value)) std::cout << "To nie jest liczba całkowita, spróbuj jeszcze raz.\n";
    return value;
}

double readDouble(const std::string &prompt) {
    double value = 0;
    while (true) {
        std::string text = readLine(prompt);
        for (char &c: text)
            if (c == ',') c = '.';
        if (parseDouble(text, value)) return value;
        std::cout << "To nie jest liczba, spróbuj jeszcze raz.\n";
    }
}

void saveToFiles(const Shop &shop) {
    if (!shop.save()) std::cout << "UWAGA: nie udało się zapisać plików!\n";
}

void placeOrderDialog(Shop &shop) {
    printTable(shop.productRows());
    int customerId = readInt("ID klienta: ");
    std::map<int, int> cart;
    while (true) {
        int productId = readInt("ID produktu (0 = koniec zakupów): ");
        if (productId == 0) break;
        cart[productId] += readInt("Ilość: ");
    }
    std::string message;
    bool ok = shop.placeOrder(customerId, cart, message);
    std::cout << message << '\n';
    if (ok) saveToFiles(shop);
}

void addCustomerDialog(Shop &shop) {
    std::string name = readLine("Imię: ");
    std::string surname = readLine("Nazwisko: ");
    int discount = readInt("Rabat w % (0-50): ");
    if (!validText(name) || !validText(surname) || discount < 0 || discount > 50) {
        std::cout << "Niepoprawne dane (puste pole, średnik albo rabat poza zakresem 0-50).\n";
        return;
    }
    std::cout << "Dodano klienta o ID " << shop.addCustomer(name, surname, discount) << ".\n";
    saveToFiles(shop);
}

void addProductDialog(Shop &shop) {
    std::string type = readLine("Typ (PROTEIN / VITAMIN / PREWORKOUT): ");
    for (char &c: type) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));

    std::string label1 = "Pole 1", label2 = "Pole 2";
    if (type == "PROTEIN") {
        label1 = "Waga opakowania (g)";
        label2 = "Porcja (g)";
    } else if (type == "VITAMIN") {
        label1 = "Tabletek w opakowaniu";
        label2 = "Tabletek na porcję";
    } else if (type == "PREWORKOUT") {
        label1 = "Porcji w opakowaniu";
        label2 = "Kofeina (mg na porcję)";
    }

    std::string name = readLine("Nazwa: ");
    double price = readDouble("Cena (zł): ");
    int stock = readInt("Stan magazynu: ");
    int field1 = readInt(label1 + ": ");
    int field2 = readInt(label2 + ": ");

    std::unique_ptr<Product> product = createProduct(type, shop.nextProductId(), name, price, stock, field1, field2);
    if (!product) {
        std::cout << "Niepoprawne dane (nieznany typ, puste pole, średnik albo liczby poza zakresem).\n";
        return;
    }
    shop.addProduct(std::move(product));
    std::cout << "Dodano produkt.\n";
    saveToFiles(shop);
}

void restockDialog(Shop &shop) {
    int productId = readInt("ID produktu: ");
    int quantity = readInt("Ilość w dostawie: ");
    if (shop.restock(productId, quantity)) {
        std::cout << "Przyjęto dostawę.\n";
        saveToFiles(shop);
    } else {
        std::cout << "Nie ma takiego produktu albo ilość nie jest dodatnia.\n";
    }
}

void reportDialog(const Shop &shop) {
    std::string path = "raport_" + today() + ".txt";
    if (shop.writeReport(path))
        std::cout << "Raport zapisany: " << std::filesystem::absolute(path).string() << '\n';
    else
        std::cout << "Nie udało się zapisać raportu.\n";
}

std::string findDataDir() {
    for (const char *dir: {"data/", "../data/", "../../data/"}) {
        std::ifstream test(std::string(dir) + "products.txt.txt");
        if (test) return dir;
    }
    return "data/";
}

int main(int argc, char **argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    std::string dir = argc > 1 ? argv[1] : findDataDir();
    if (!dir.empty() && dir.back() != '/' && dir.back() != '\\') dir += '/';

    Shop shop(dir);
    std::vector<std::string> warnings = shop.load();
    for (const std::string &warning: warnings) std::cout << "[!] " << warning << '\n';
    if (!warnings.empty()) {
        shop.backupFiles();
        std::cout << "Pominięte wiersze znikną przy zapisie. Oryginały są w plikach *.bak.\n";
    }

    while (true) {
        std::cout << "\n=== SKLEP Z SUPLEMENTAMI ===\n"
                "1. Katalog produktów\n"
                "2. Klienci\n"
                "3. Złóż zamówienie\n"
                "4. Historia zamówień\n"
                "5. Dodaj klienta\n"
                "6. Dodaj produkt\n"
                "7. Przyjmij dostawę\n"
                "8. Raport do pliku\n"
                "0. Zapisz i wyjdź\n";
        int choice = readInt("Wybór: ");
        if (choice == 0) break;

        switch (choice) {
            case 1: printTable(shop.productRows());
                break;
            case 2: printTable(shop.customerRows());
                break;
            case 3: placeOrderDialog(shop);
                break;
            case 4: printTable(shop.orderRows());
                break;
            case 5: addCustomerDialog(shop);
                break;
            case 6: addProductDialog(shop);
                break;
            case 7: restockDialog(shop);
                break;
            case 8: reportDialog(shop);
                break;
            default: std::cout << "Nie ma takiej opcji.\n";
        }
    }

    saveToFiles(shop);
    std::cout << "Zapisano. Do widzenia!\n";
    return 0;
}
