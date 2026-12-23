#pragma once
#include <algorithm>
#include <string>
#include <vector>
#include "warehouse.hpp"

// Банковский счёт
class BankAccount {
    std::string iban_;
    double balance_;
    bool frozen_ = false;
public:
    BankAccount(const std::string& iban, double balance) : iban_(iban), balance_(balance) {}
    double balance() const { return balance_; }
    void deposit(double amount) {
        if (amount <= 0) throw InvalidDataException("сумма должна быть положительной");
        balance_ += amount;
    }
    void transferTo(BankAccount& other, double amount) {
        if (amount <= 0) throw InvalidDataException("сумма должна быть положительной");
        ensureActive();
        other.ensureActive();
        if (amount > balance_) throw InsufficientFundsException("на счёте " + iban_);
        balance_ -= amount;
        other.balance_ += amount;
    }
    void freeze() { frozen_ = true; }
    void ensureActive() const {
        if (frozen_) throw AccessDeniedException("счёт заморожен: " + iban_);
    }
};

// Поставщик
class Supplier {
    std::string name_;
    BankAccount* account_;
    double rating_ = 5.0;
    int lateDeliveries_ = 0;
public:
    Supplier(const std::string& name, BankAccount& account) : name_(name), account_(&account) {}
    const std::string& name() const { return name_; }
    double rating() const { return rating_; }
    int lateDeliveries() const { return lateDeliveries_; }
    BankAccount& account() const { return *account_; }
    void rate(double score) {
        if (score < 0 || score > 5) throw InvalidDataException("оценка от 0 до 5");
        rating_ = (rating_ + score) / 2;
    }
    bool isReliable() const { return rating_ >= 3.5; }
    void registerDelay() {
        ++lateDeliveries_;
        rating_ = std::max(0.0, rating_ - 0.5);
    }
};

// Заказ на закупку
class PurchaseOrder {
    Supplier* supplier_;
    const Material* material_;
    int quantity_;
    bool paid_ = false;
    bool received_ = false;
public:
    PurchaseOrder(Supplier& s, const Material& m, int qty) : supplier_(&s), material_(&m), quantity_(qty) {
        if (!s.isReliable()) throw InvalidDataException("ненадёжный поставщик");
    }
    double total() const { return material_->costOf(quantity_); }
    void pay(BankAccount& from) {
        if (paid_) throw InvalidOrderStateException("закупка уже оплачена");
        from.transferTo(supplier_->account(), total());
        paid_ = true;
    }
    void receive(Warehouse& w) {
        if (!paid_ || received_) throw InvalidOrderStateException("приёмка невозможна");
        w.store(material_->code(), quantity_);
        received_ = true;
    }
};

// Клиент завода
class Customer {
    std::string name_;
    BankAccount* account_;
    int completedOrders_ = 0;
    double totalSpent_ = 0;
public:
    Customer(const std::string& name, BankAccount& account) : name_(name), account_(&account) {}
    const std::string& name() const { return name_; }
    int completedOrders() const { return completedOrders_; }
    double totalSpent() const { return totalSpent_; }
    BankAccount& account() const { return *account_; }
    void registerPurchase() { ++completedOrders_; }
    double discount() const { return completedOrders_ >= 5 ? 0.05 : 0.0; }
    void addSpending(double amount) { totalSpent_ += amount; }
    bool isVip() const { return totalSpent_ >= 100000; }
};

// Позиция заказа клиента
class OrderItem {
    const Product* product_;
    int quantity_;
public:
    OrderItem(const Product& p, int qty) : product_(&p), quantity_(qty) {
        if (qty <= 0) throw InvalidDataException("неверное количество");
    }
    double subtotal() const { return product_->priceFor(quantity_); }
    void release(Warehouse& w) const { w.withdraw(product_->sku(), quantity_); }
    bool canBeReleased(const Warehouse& w) const { return w.stockOf(product_->sku()) >= quantity_; }
};

// Счёт на оплату
class Invoice {
    double amount_;
    double vatRate_;
    bool paid_ = false;
    int overdueDays_ = 0;
public:
    Invoice(double amount, double vat) : amount_(amount), vatRate_(vat) {}
    double totalWithVat() const { return amount_ * (1 + vatRate_); }
    void settle(BankAccount& from, BankAccount& to) {
        if (paid_) throw InvalidOrderStateException("счёт уже оплачен");
        from.transferTo(to, totalWithVat());
        paid_ = true;
    }
    bool isPaid() const { return paid_; }
    double penalty(int daysLate) {
        overdueDays_ = paid_ ? 0 : std::max(0, daysLate);
        return totalWithVat() * 0.001 * overdueDays_;
    }
};

// Заказ клиента
class SalesOrder {
    Customer* customer_;
    std::vector<OrderItem> items_;
    bool fulfilled_ = false;
public:
    explicit SalesOrder(Customer& c) : customer_(&c) {}
    void addItem(const OrderItem& item) { items_.push_back(item); }
    double total() const {
        double sum = 0;
        for (const auto& i : items_) sum += i.subtotal();
        return sum * (1 - customer_->discount());
    }
    Invoice makeInvoice(double vat) const {
        if (items_.empty()) throw InvalidOrderStateException("пустой заказ");
        return Invoice(total(), vat);
    }
    void fulfil(Warehouse& w, const Invoice& invoice) {
        if (fulfilled_ || !invoice.isPaid()) throw InvalidOrderStateException("отгрузка невозможна");
        for (const auto& i : items_)
            if (!i.canBeReleased(w)) throw InsufficientStockException("не хватает готовой продукции");
        for (const auto& i : items_) i.release(w);
        customer_->registerPurchase();
        fulfilled_ = true;
    }
};

// Грузовик для доставки
class Truck {
    std::string plate_;
    double maxLoad_;
    double load_ = 0;
    int trips_ = 0;
public:
    Truck(const std::string& plate, double maxLoad) : plate_(plate), maxLoad_(maxLoad) {}
    void loadCargo(const Material& m, int qty) {
        double w = m.weightOf(qty);
        if (load_ + w > maxLoad_) throw StorageOverflowException("перегруз " + plate_);
        load_ += w;
    }
    void unload() { load_ = 0; }
    double freeCapacity() const { return maxLoad_ - load_; }
    bool completeTrip() {
        unload();
        return ++trips_ % 50 == 0;
    }
};

// Рейс доставки
class Delivery {
    Truck* truck_;
    double distanceKm_;
    bool departed_ = false;
    std::string destination_;
public:
    Delivery(Truck& t, double km) : truck_(&t), distanceKm_(km) {}
    void depart() {
        if (departed_) throw InvalidOrderStateException("рейс уже в пути");
        departed_ = true;
    }
    double cost(double pricePerKm) const { return distanceKm_ * pricePerKm; }
    void arrive() {
        if (!departed_) throw InvalidOrderStateException("рейс не начат");
        truck_->unload();
        departed_ = false;
    }
    void route(const std::string& destination) {
        if (departed_) throw InvalidOrderStateException("рейс уже в пути");
        destination_ = destination;
    }
};
