#pragma once
#include <algorithm>
#include <string>
#include <vector>
#include "hr.hpp"

// Датчик оборудования
class Sensor {
    std::string type_;
    double value_ = 0;
    double limit_;
    int alarmCount_ = 0;
public:
    Sensor(const std::string& type, double limit) : type_(type), limit_(limit) {}
    void read(double value) { value_ = value; }
    bool isCritical() const { return value_ > limit_; }
    double loadPercent() const { return value_ / limit_ * 100; }
    bool registerAlarm() {
        if (isCritical()) ++alarmCount_;
        return alarmCount_ >= 3;
    }
};

// Станок
class Machine {
    std::string serial_;
    std::string requiredSkill_;
    int hoursSinceService_ = 0;
    int serviceInterval_;
    bool broken_ = false;
    std::vector<Sensor> sensors_;
    double purchaseCost_ = 10000;
    int ageYears_ = 0;
public:
    Machine(const std::string& serial, const std::string& skill, int interval)
        : serial_(serial), requiredSkill_(skill), serviceInterval_(interval) {}
    virtual ~Machine() = default;
    const std::string& serial() const { return serial_; }
    void attachSensor(const Sensor& s) { sensors_.push_back(s); }
    bool hasCriticalReadings() const {
        for (const auto& s : sensors_)
            if (s.isCritical()) return true;
        return false;
    }
    void operate(const Worker& w, int hours, int year) {
        if (broken_ || hasCriticalReadings()) throw MachineUnavailableException(serial_);
        if (!w.hasSkill(requiredSkill_, year)) throw UnqualifiedWorkerException(w.name() + ": нужен навык " + requiredSkill_);
        if (hoursSinceService_ + hours > serviceInterval_) throw MaintenanceRequiredException(serial_);
        hoursSinceService_ += hours;
    }
    void breakDown() { broken_ = true; }
    void restore() { broken_ = false; hoursSinceService_ = 0; }
    virtual int unitsPerHour() const { return 10; }
    void passYear() { ++ageYears_; }
    double depreciatedValue() const { return std::max(0.0, purchaseCost_ * (1 - 0.1 * ageYears_)); }
};

// Станок с ЧПУ
class CncMachine : public Machine {
    std::string program_;
    int axes_;
public:
    CncMachine(const std::string& serial, int axes) : Machine(serial, "cnc", 200), axes_(axes) {}
    void loadProgram(const std::string& p) {
        if (p.empty()) throw InvalidDataException("пустая программа ЧПУ");
        program_ = p;
    }
    bool isReady() const { return !program_.empty() && !hasCriticalReadings(); }
    int unitsPerHour() const override { return 5 * axes_; }
};

// Промышленный робот
class IndustrialRobot : public Machine {
    double payload_;
    bool cageClosed_ = false;
public:
    IndustrialRobot(const std::string& serial, double payload)
        : Machine(serial, "robotics", 500), payload_(payload) {}
    void closeCage() { cageClosed_ = true; }
    void lift(double weight) const {
        if (!cageClosed_) throw SafetyViolationException("ограждение робота открыто");
        if (weight > payload_) throw MachineUnavailableException("превышена грузоподъёмность");
    }
    int unitsPerHour() const override { return 40; }
};

// Запасная часть
class SparePart {
    std::string partNumber_;
    int inStock_;
    double price_;
    int minStock_ = 2;
public:
    SparePart(const std::string& number, int stock, double price) : partNumber_(number), inStock_(stock), price_(price) {}
    const std::string& partNumber() const { return partNumber_; }
    int stock() const { return inStock_; }
    double price() const { return price_; }
    double consume(int qty) {
        if (qty > inStock_) throw InsufficientStockException("нет запчасти " + partNumber_);
        inStock_ -= qty;
        return price_ * qty;
    }
    void replenish(int qty) { inStock_ += qty; }
    bool needsRestock() const { return inStock_ < minStock_; }
};

// Заявка на техобслуживание
class MaintenanceTicket {
    Machine* machine_;
    Engineer* engineer_ = nullptr;
    double partsCost_ = 0;
    bool closed_ = false;
    std::string issue_;
public:
    explicit MaintenanceTicket(Machine& m) : machine_(&m) {}
    void assignEngineer(Engineer& e) {
        if (!e.canService("mechanics")) throw UnqualifiedWorkerException(e.name() + " не механик");
        engineer_ = &e;
    }
    void usePart(SparePart& p, int qty) { partsCost_ += p.consume(qty); }
    double close() {
        if (closed_ || !engineer_) throw InvalidOrderStateException("заявку нельзя закрыть");
        machine_->restore();
        engineer_->closeIncident();
        closed_ = true;
        return partsCost_;
    }
    bool isClosed() const { return closed_; }
    void describeIssue(const std::string& text) {
        if (text.empty()) throw InvalidDataException("пустое описание неисправности");
        issue_ = text;
    }
};

// Учёт простоев
class DowntimeLog {
    std::vector<std::pair<const Machine*, int>> records_;
public:
    void record(const Machine& m, int hours) {
        if (hours <= 0) throw InvalidDataException("неверная длительность простоя");
        records_.emplace_back(&m, hours);
    }
    int totalFor(const Machine& m) const {
        int total = 0;
        for (const auto& r : records_)
            if (r.first == &m) total += r.second;
        return total;
    }
    double availability(const Machine& m, int plannedHours) const {
        return 100.0 * (plannedHours - totalFor(m)) / plannedHours;
    }
};
