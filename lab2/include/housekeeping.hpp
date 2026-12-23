#pragma once
#include <string>
#include "people.hpp"
#include "rooms.hpp"

// Расходный материал (мыло, полотенца, ...)
class InventoryItem {
    std::string name_;
    int quantity_;
    int minimumLevel_;
public:
    InventoryItem(const std::string& name, int quantity, int minimumLevel)
        : name_(name), quantity_(quantity), minimumLevel_(minimumLevel) {
        if (name_.empty()) throw InvalidDataException("пустое название материала");
        if (quantity_ < 0 || minimumLevel_ < 0) throw InvalidDataException("отрицательный остаток");
    }
    const std::string& name() const { return name_; }
    int quantity() const { return quantity_; }
    int minimumLevel() const { return minimumLevel_; }
    void consume(int amount) {
        if (amount <= 0) throw InvalidDataException("списание должно быть положительным");
        if (amount > quantity_) throw InvalidDataException("недостаточно материала: " + name_);
        quantity_ -= amount;
    }
    void restock(int amount) {
        if (amount <= 0) throw InvalidDataException("пополнение должно быть положительным");
        quantity_ += amount;
    }
    bool needsRestock() const { return quantity_ <= minimumLevel_; }
};

// Горничная
class Housekeeper : public Employee {
    int assignedFloor_;
    int tasksDone_ = 0;
public:
    Housekeeper(const Employee& base, int assignedFloor) : Employee(base), assignedFloor_(assignedFloor) {
        if (assignedFloor_ <= 0) throw InvalidDataException("неверный этаж горничной");
    }
    int assignedFloor() const { return assignedFloor_; }
    int tasksDone() const { return tasksDone_; }
    void assignFloor(int floor) {
        if (floor <= 0) throw InvalidDataException("неверный этаж");
        assignedFloor_ = floor;
    }
    void recordCompletedTask() { ++tasksDone_; }
    bool isAssignedTo(int floor) const { return assignedFloor_ == floor; }
};

// Задача на уборку номера
class CleaningTask {
    Room* room_;
    Housekeeper* housekeeper_;
    bool done_ = false;
public:
    CleaningTask(Room& room, Housekeeper& housekeeper) : room_(&room), housekeeper_(&housekeeper) {}
    bool isDone() const { return done_; }
    void reassign(Housekeeper& next) {
        if (done_) throw InvalidStatusTransitionException("задача уже выполнена");
        if (next.assignedFloor() != room_->floor())
            throw InvalidDataException("горничная не закреплена за этажом номера");
        housekeeper_ = &next;
    }
    void complete() {
        if (done_) throw InvalidStatusTransitionException("задача уже выполнена");
        if (housekeeper_->assignedFloor() != room_->floor())
            throw InvalidDataException("горничная не закреплена за этажом номера");
        done_ = true;
        housekeeper_->recordCompletedTask();
        if (room_->status() == RoomStatus::Cleaning) room_->markAvailable();
    }
};

// Техник по обслуживанию
class Technician : public Employee {
    std::string specialty_;
    int requestsClosed_ = 0;
public:
    Technician(const Employee& base, const std::string& specialty) : Employee(base), specialty_(specialty) {
        if (specialty_.empty()) throw InvalidDataException("пустая специализация техника");
    }
    const std::string& specialty() const { return specialty_; }
    int requestsClosed() const { return requestsClosed_; }
    bool canHandle(const std::string& category) const { return category == specialty_; }
    void recordClosedRequest() { ++requestsClosed_; }
};

// Заявка на ремонт
class MaintenanceRequest {
    int id_;
    Room* room_;
    std::string description_;
    Technician* technician_ = nullptr;
    bool resolved_ = false;
    Money cost_;
public:
    MaintenanceRequest(int id, Room& room, const std::string& description)
        : id_(id), room_(&room), description_(description), cost_(0) {
        if (id_ <= 0 || description_.empty()) throw InvalidDataException("неверные данные заявки на ремонт");
    }
    int id() const { return id_; }
    bool isResolved() const { return resolved_; }
    Money cost() const { return cost_; }
    void assign(Technician& technician) {
        if (resolved_) throw InvalidStatusTransitionException("заявка уже выполнена");
        if (!technician.canHandle("сантехника"))
            throw InvalidDataException("техник не специализируется на сантехнике");
        technician_ = &technician;
    }
    void resolve(const Money& repairCost) {
        if (resolved_) throw InvalidStatusTransitionException("заявка уже выполнена");
        if (technician_ == nullptr) throw InvalidStatusTransitionException("заявка не назначена технику");
        resolved_ = true;
        cost_ = repairCost;
        technician_->recordClosedRequest();
        if (room_->status() != RoomStatus::Occupied) room_->markAvailable();
    }
};

// Забытая вещь
class LostItem {
    std::string description_;
    Room* foundInRoom_;
    Date foundDate_;
    bool claimed_ = false;
public:
    LostItem(const std::string& description, Room& room, const Date& foundDate)
        : description_(description), foundInRoom_(&room), foundDate_(foundDate) {
        if (description_.empty()) throw InvalidDataException("пустое описание забытой вещи");
    }
    const std::string& description() const { return description_; }
    const Room& room() const { return *foundInRoom_; }
    const Date& foundDate() const { return foundDate_; }
    bool isClaimed() const { return claimed_; }
    void claim() {
        if (claimed_) throw InvalidStatusTransitionException("вещь уже возвращена");
        claimed_ = true;
    }
    int daysStored(const Date& today) const {
        const int days = foundDate_.daysTo(today);
        if (days < 0) throw InvalidDataException("дата раньше даты находки");
        return days;
    }
    bool isExpired(const Date& today) const { return daysStored(today) > 90; }
};
