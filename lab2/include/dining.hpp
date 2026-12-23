#pragma once
#include <algorithm>
#include <string>
#include <vector>
#include "billing.hpp"
#include "people.hpp"
#include "rooms.hpp"

// Блюдо в меню ресторана
class MenuItem {
    std::string name_;
    Money price_;
    std::string category_;
    bool available_ = true;
public:
    MenuItem(const std::string& name, const Money& price, const std::string& category)
        : name_(name), price_(price), category_(category) {
        if (name_.empty() || category_.empty()) throw InvalidDataException("неполные данные блюда");
    }
    const std::string& name() const { return name_; }
    Money price() const { return price_; }
    const std::string& category() const { return category_; }
    bool isAvailable() const { return available_; }
    void markUnavailable() { available_ = false; }
    void markAvailable() { available_ = true; }
    Money priceWithTax(const TaxRule& tax) const { return tax.withTax(price_); }
};

// Меню ресторана
class Menu {
    std::string title_;
    std::vector<MenuItem*> items_;
public:
    explicit Menu(const std::string& title) : title_(title) {
        if (title_.empty()) throw InvalidDataException("пустое название меню");
    }
    const std::string& title() const { return title_; }
    void addItem(MenuItem& item) {
        if (std::find(items_.begin(), items_.end(), &item) != items_.end())
            throw InvalidDataException("блюдо уже в меню");
        items_.push_back(&item);
    }
    MenuItem& findItem(const std::string& name) const {
        for (MenuItem* item : items_)
            if (item->name() == name) return *item;
        throw InvalidDataException("блюдо не найдено: " + name);
    }
    std::vector<MenuItem*> availableItems() const {
        std::vector<MenuItem*> result;
        for (MenuItem* item : items_)
            if (item->isAvailable()) result.push_back(item);
        return result;
    }
    Money averagePrice() const {
        const auto available = availableItems();
        if (available.empty()) return Money(0);
        Money sum;
        for (const MenuItem* item : available) sum = sum.add(item->price());
        return Money(sum.cents() / static_cast<long long>(available.size()));
    }
};

// Столик в ресторане
class Table {
    int number_;
    int seats_;
    bool reserved_ = false;
public:
    Table(int number, int seats) : number_(number), seats_(seats) {
        if (number <= 0 || seats <= 0) throw InvalidDataException("неверные параметры столика");
    }
    int number() const { return number_; }
    int seats() const { return seats_; }
    bool isReserved() const { return reserved_; }
    bool fits(int guests) const { return guests > 0 && guests <= seats_; }
    void reserve(int guests) {
        if (reserved_) throw InvalidStatusTransitionException("столик уже занят");
        if (!fits(guests)) throw CapacityExceededException("столик не вмещает компанию");
        reserved_ = true;
    }
    void release() {
        if (!reserved_) throw InvalidStatusTransitionException("столик не был занят");
        reserved_ = false;
    }
};

// Ресторан гостиницы
class Restaurant {
    std::string name_;
    Menu* menu_;
    std::vector<Table> tables_;
public:
    Restaurant(const std::string& name, Menu& menu) : name_(name), menu_(&menu) {
        if (name_.empty()) throw InvalidDataException("пустое название ресторана");
    }
    const std::string& name() const { return name_; }
    Menu& menu() const { return *menu_; }
    const std::vector<Table>& tables() const { return tables_; }
    void addTable(const Table& table) { tables_.push_back(table); }
    int seatParty(int guests) {
        for (Table& table : tables_) {
            if (!table.isReserved() && table.fits(guests)) {
                table.reserve(guests);
                return table.number();
            }
        }
        throw CapacityExceededException("нет свободного столика для компании");
    }
    void releaseTable(int tableNumber) {
        for (Table& table : tables_) {
            if (table.number() == tableNumber) {
                table.release();
                return;
            }
        }
        throw InvalidDataException("столик не найден: " + std::to_string(tableNumber));
    }
    int freeTableCount() const {
        int count = 0;
        for (const Table& table : tables_) count += !table.isReserved();
        return count;
    }
    int largestTable() const {
        int largest = 0;
        for (const Table& table : tables_)
            if (table.seats() > largest) largest = table.seats();
        return largest;
    }
};

// Официант
class Waiter : public Employee {
    std::vector<int> assignedTables_;
    Money tips_;
public:
    explicit Waiter(const Employee& base) : Employee(base), tips_(0) {}
    Money tips() const { return tips_; }
    void assignTable(int tableNumber) {
        if (tableNumber <= 0) throw InvalidDataException("неверный номер столика");
        if (servesTable(tableNumber)) throw InvalidDataException("столик уже закреплён за официантом");
        assignedTables_.push_back(tableNumber);
    }
    void addTip(const Money& tip) { tips_ = tips_.add(tip); }
    bool servesTable(int tableNumber) const {
        return std::find(assignedTables_.begin(), assignedTables_.end(), tableNumber) != assignedTables_.end();
    }
    Money calculatePay() const override { return salary().add(tips_); }
};

// Заказ еды в номер
class RoomServiceOrder {
    Room* room_;
    std::vector<MenuItem*> items_;
    Waiter* waiter_ = nullptr;
    bool delivered_ = false;
public:
    explicit RoomServiceOrder(Room& room) : room_(&room) {}
    bool isDelivered() const { return delivered_; }
    void addItem(MenuItem& item) {
        if (!item.isAvailable()) throw InvalidDataException("блюдо недоступно: " + item.name());
        items_.push_back(&item);
    }
    Money total() const {
        Money sum;
        for (const MenuItem* item : items_) sum = sum.add(item->price());
        return sum;
    }
    void assignWaiter(Waiter& waiter) { waiter_ = &waiter; }
    void deliver() {
        if (delivered_) throw InvalidStatusTransitionException("заказ уже доставлен");
        if (items_.empty()) throw InvalidDataException("пустой заказ");
        if (waiter_ == nullptr) throw InvalidDataException("заказ не передан официанту");
        delivered_ = true;
    }
    InvoiceItem toInvoiceItem() const {
        if (items_.empty()) throw InvalidDataException("пустой заказ");
        return InvoiceItem("Доставка в номер " + std::to_string(room_->number()), total(), 1);
    }
};
