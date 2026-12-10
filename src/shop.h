#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "customer.h"
#include "order.h"
#include "products.h"
#include "table.h"

class Shop {
    std::string dir;
    std::vector<std::unique_ptr<Product> > products;
    std::vector<Customer> customers;
    std::vector<Order> orders;

    Product *findProduct(int id) const;

    const Customer *findCustomer(int id) const;

    Order *findOrder(int id);

    int nextCustomerId() const;

    int nextOrderId() const;

public:
    explicit Shop(const std::string &dataDir) : dir(dataDir) {
    }

    std::vector<std::string> load();

    bool save() const;

    void backupFiles() const;

    TextTable productRows() const;

    TextTable customerRows() const;

    TextTable orderRows() const;

    int nextProductId() const;

    void addProduct(std::unique_ptr<Product> product);

    int addCustomer(const std::string &name, const std::string &surname, int discountPercent);

    bool restock(int productId, int quantity);

    bool placeOrder(int customerId, const std::map<int, int> &cart, std::string &message);

    bool writeReport(const std::string &path) const;
};
