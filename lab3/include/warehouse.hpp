#pragma once
#include <algorithm>
#include <map>
#include <string>
#include <vector>
#include "exceptions.hpp"

// Сырьё или материал
class Material {
    std::string code_;
    std::string title_;
    double unitPrice_;
    double unitWeight_;
    std::string measureUnit_ = "кг";
public:
    Material(const std::string& code, const std::string& title, double price, double weight)
        : code_(code), title_(title), unitPrice_(price), unitWeight_(weight) {
        if (code.empty() || price < 0 || weight <= 0) throw InvalidDataException("неверный материал");
    }
    const std::string& code() const { return code_; }
    const std::string& title() const { return title_; }
    double costOf(int qty) const { return unitPrice_ * qty; }
    double weightOf(int qty) const { return unitWeight_ * qty; }
    void reprice(double newPrice) {
        if (newPrice < 0) throw InvalidDataException("отрицательная цена");
        unitPrice_ = newPrice;
    }
    std::string describe(int qty) const { return title_ + ": " + std::to_string(qty) + " " + measureUnit_; }
};

// Готовое изделие
class Product {
    std::string sku_;
    std::string title_;
    double basePrice_;
    int warrantyMonths_ = 12;
public:
    Product(const std::string& sku, const std::string& title, double price)
        : sku_(sku), title_(title), basePrice_(price) {}
    const std::string& sku() const { return sku_; }
    const std::string& title() const { return title_; }
    double priceFor(int qty) const { return basePrice_ * qty * (qty >= 100 ? 0.9 : 1.0); }
    bool isUnderWarranty(int monthsInUse) const { return monthsInUse <= warrantyMonths_; }
};

// Ячейка хранения
class StorageCell {
    std::string itemCode_;
    int quantity_ = 0;
    int capacity_;
public:
    explicit StorageCell(int capacity) : capacity_(capacity) {}
    int quantityOf(const std::string& code) const { return code == itemCode_ ? quantity_ : 0; }
    int freeSpaceFor(const std::string& code) const {
        return (quantity_ == 0 || code == itemCode_) ? capacity_ - quantity_ : 0;
    }
    int put(const std::string& code, int qty) {
        int moved = std::min(qty, freeSpaceFor(code));
        if (moved > 0) { itemCode_ = code; quantity_ += moved; }
        return moved;
    }
    int take(const std::string& code, int qty) {
        int moved = std::min(qty, quantityOf(code));
        quantity_ -= moved;
        return moved;
    }
};

// Склад
class Warehouse {
    std::string name_;
    std::vector<StorageCell> cells_;
    int operations_ = 0;
public:
    Warehouse(const std::string& name, int cellCount, int cellCapacity)
        : name_(name), cells_(cellCount, StorageCell(cellCapacity)) {}
    const std::string& name() const { return name_; }
    int stockOf(const std::string& code) const {
        int total = 0;
        for (const auto& c : cells_) total += c.quantityOf(code);
        return total;
    }
    void store(const std::string& code, int qty) {
        if (qty <= 0) throw InvalidDataException("количество должно быть положительным");
        int space = 0;
        for (const auto& c : cells_) space += c.freeSpaceFor(code);
        if (space < qty) throw StorageOverflowException("на складе " + name_ + " нет места для " + code);
        for (auto& c : cells_) qty -= c.put(code, qty);
    }
    void withdraw(const std::string& code, int qty) {
        if (qty <= 0) throw InvalidDataException("количество должно быть положительным");
        if (stockOf(code) < qty) throw InsufficientStockException("не хватает " + code);
        for (auto& c : cells_) qty -= c.take(code, qty);
    }
    void transferTo(Warehouse& other, const std::string& code, int qty) {
        if (stockOf(code) < qty) throw InsufficientStockException("не хватает " + code);
        other.store(code, qty);
        withdraw(code, qty);
    }
    bool needsAudit() {
        bool due = ++operations_ >= 100;
        if (due) operations_ = 0;
        return due;
    }
};

// Правило минимального остатка
class ReorderRule {
    const Material* material_;
    int minimum_;
    int batch_;
public:
    ReorderRule(const Material& m, int minimum, int batch) : material_(&m), minimum_(minimum), batch_(batch) {}
    const Material& material() const { return *material_; }
    int quantityToOrder(const Warehouse& w) const {
        return w.stockOf(material_->code()) < minimum_ ? batch_ : 0;
    }
};

// Инвентаризация
class InventoryAudit {
    std::map<std::string, int> counted_;
    int year_;
    std::string auditor_;
public:
    explicit InventoryAudit(int year) : year_(year) {}
    void recordCount(const Material& m, int qty) { counted_[m.code()] = qty; }
    int discrepancy(const Warehouse& w, const Material& m) const {
        auto it = counted_.find(m.code());
        if (it == counted_.end()) throw ItemNotFoundException("позиция не пересчитана: " + m.code());
        return it->second - w.stockOf(m.code());
    }
    bool isOutdated(int currentYear) const { return currentYear > year_; }
    void sign(const std::string& auditor) {
        if (!auditor_.empty()) throw InvalidOrderStateException("акт уже подписан");
        auditor_ = auditor;
    }
};
