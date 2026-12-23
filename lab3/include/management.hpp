#pragma once
#include <algorithm>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "commerce.hpp"
#include "production.hpp"
#include "quality.hpp"

// Ведомость заработной платы
class Payroll {
    std::vector<const Employee*> staff_;
    double paidTotal_ = 0;
public:
    void enroll(const Employee& e) { staff_.push_back(&e); }
    double fund() const {
        double total = 0;
        for (const auto* e : staff_) total += e->calculatePay();
        return total;
    }
    void payAll(BankAccount& company, BankAccount& salaryAccount) const { company.transferTo(salaryAccount, fund()); }
    void registerPayment() { paidTotal_ += fund(); }
};

// Бюджет по статьям
class Budget {
    std::map<std::string, double> limits_;
    std::map<std::string, double> spent_;
    bool closed_ = false;
public:
    void allocate(const std::string& item, double amount) { limits_[item] += amount; }
    double remaining(const std::string& item) const {
        auto l = limits_.find(item);
        if (l == limits_.end()) throw ItemNotFoundException("нет статьи " + item);
        auto s = spent_.find(item);
        return l->second - (s == spent_.end() ? 0 : s->second);
    }
    void spend(const std::string& item, double amount) {
        if (amount > remaining(item)) throw InsufficientFundsException("превышен бюджет: " + item);
        spent_[item] += amount;
    }
    void close() { closed_ = true; }
    void reallocate(const std::string& from, const std::string& to, double amount) {
        if (closed_) throw InvalidOrderStateException("бюджет закрыт");
        if (amount > remaining(from)) throw InsufficientFundsException("мало средств в статье " + from);
        limits_[from] -= amount;
        limits_[to] += amount;
    }
};

// Расчёт себестоимости и прибыли
class CostCalculator {
    double overheadRate_;
public:
    explicit CostCalculator(double overhead) : overheadRate_(overhead) {}
    double fullCost(const BillOfMaterials& bom, int units) const { return bom.unitCost() * units * (1 + overheadRate_); }
    double profit(const SalesOrder& order, const BillOfMaterials& bom, int units) const {
        return order.total() - fullCost(bom, units);
    }
};

// Счётчик электроэнергии
class EnergyMeter {
    double kwh_ = 0;
    double tariff_;
    double peakKwh_ = 0;
public:
    explicit EnergyMeter(double tariff) : tariff_(tariff) {}
    void consume(double kwh) {
        if (kwh < 0) throw InvalidDataException("отрицательный расход");
        kwh_ += kwh;
    }
    double bill() const { return kwh_ * tariff_; }
    void resetPeriod() { kwh_ = 0; }
    bool registerPeak(double kwh) {
        consume(kwh);
        bool isPeak = kwh > peakKwh_;
        if (isPeak) peakKwh_ = kwh;
        return isPeak;
    }
};

// Средство индивидуальной защиты
class ProtectiveGear {
    std::string kind_;
    int wearLeft_;
    int replacements_ = 0;
public:
    ProtectiveGear(const std::string& kind, int wear) : kind_(kind), wearLeft_(wear) {}
    const std::string& kind() const { return kind_; }
    int wearLeft() const { return wearLeft_; }
    void use() {
        if (wearLeft_ == 0) throw SafetyViolationException("СИЗ изношено: " + kind_);
        --wearLeft_;
    }
    void replace(int newWear) {
        wearLeft_ = newWear;
        ++replacements_;
    }
};

// Инструктаж по технике безопасности
class SafetyBriefing {
    std::vector<const Employee*> attendees_;
    std::string topic_;
public:
    explicit SafetyBriefing(const std::string& topic) : topic_(topic) {}
    void sign(const Employee& e) { attendees_.push_back(&e); }
    void admit(const Employee& e, ProtectiveGear& gear) const {
        if (std::find(attendees_.begin(), attendees_.end(), &e) == attendees_.end())
            throw SafetyViolationException(e.name() + " не прошёл инструктаж: " + topic_);
        gear.use();
    }
};

// Происшествие на производстве
class Incident {
    const Workshop* place_;
    int severity_;
    bool investigated_ = false;
public:
    Incident(const Workshop& place, int severity) : place_(&place), severity_(severity) {}
    bool requiresEvacuation() const { return severity_ >= 4; }
    bool happenedIn(const Workshop& w) const { return place_ == &w; }
    void investigate() { investigated_ = true; }
};

// Служба безопасности труда
class SafetyService {
    std::vector<Incident> journal_;
public:
    void handle(const Incident& incident, Workshop& workshop) {
        journal_.push_back(incident);
        if (incident.requiresEvacuation() && incident.happenedIn(workshop)) workshop.evacuate();
    }
    int incidentsIn(const Workshop& w) const {
        int n = 0;
        for (const auto& i : journal_) n += i.happenedIn(w);
        return n;
    }
};

// Уведомление
class Notification {
    std::string text_;
    bool read_ = false;
    int priority_ = 0;
public:
    explicit Notification(const std::string& text) : text_(text) {}
    std::string open() { read_ = true; return "[уведомление] " + text_; }
    bool isUnread() const { return !read_; }
    void raisePriority() { priority_ = std::min(3, priority_ + 1); }
};

// Центр уведомлений
class NotificationCenter {
    std::vector<Notification> inbox_;
public:
    void publish(const std::string& text) { inbox_.emplace_back(text); }
    void checkStock(const ReorderRule& rule, const Warehouse& w) {
        if (rule.quantityToOrder(w) > 0) publish("Пора заказать: " + rule.material().title());
    }
    std::vector<std::string> readAll() {
        std::vector<std::string> result;
        for (auto& n : inbox_)
            if (n.isUnread()) result.push_back(n.open());
        return result;
    }
};
