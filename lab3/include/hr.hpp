#pragma once
#include <algorithm>
#include <set>
#include <string>
#include <vector>
#include "exceptions.hpp"

// Квалификационный сертификат сотрудника
class Certificate {
    std::string skill_;
    int expiryYear_;
public:
    Certificate(const std::string& skill, int expiryYear) : skill_(skill), expiryYear_(expiryYear) {}
    const std::string& skill() const { return skill_; }
    bool isValidIn(int year) const { return year <= expiryYear_; }
    void prolong(int years) {
        if (years <= 0) throw InvalidDataException("срок продления должен быть положительным");
        expiryYear_ += years;
    }
};

// Сотрудник завода
class Employee {
    std::string name_;
    int id_;
    double baseSalary_;
    std::vector<Certificate> certificates_;
    int hireYear_ = 2020;
public:
    Employee(const std::string& name, int id, double salary) : name_(name), id_(id), baseSalary_(salary) {
        if (name.empty() || salary < 0) throw InvalidDataException("неверные данные сотрудника");
    }
    virtual ~Employee() = default;
    const std::string& name() const { return name_; }
    int id() const { return id_; }
    double salary() const { return baseSalary_; }
    void addCertificate(const Certificate& c) { certificates_.push_back(c); }
    bool hasSkill(const std::string& skill, int year) const {
        return std::any_of(certificates_.begin(), certificates_.end(),
            [&](const Certificate& c) { return c.skill() == skill && c.isValidIn(year); });
    }
    void raiseSalary(double percent) {
        if (percent <= 0 || percent > 100) throw InvalidDataException("неверный процент повышения");
        baseSalary_ *= 1 + percent / 100;
    }
    virtual double calculatePay() const { return baseSalary_; }
    int experienceYears(int year) const { return std::max(0, year - hireYear_); }
};

// Рабочий производственной линии
class Worker : public Employee {
    int unitsProduced_ = 0;
    double bonusPerUnit_;
    int fatigue_ = 0;
public:
    Worker(const std::string& name, int id, double salary, double bonus)
        : Employee(name, id, salary), bonusPerUnit_(bonus) {}
    void registerOutput(int units) {
        if (units <= 0) throw InvalidDataException("выработка должна быть положительной");
        unitsProduced_ += units;
        fatigue_ = std::min(100, fatigue_ + units / 2);
    }
    void rest() { fatigue_ = 0; }
    bool isExhausted() const { return fatigue_ >= 80; }
    double calculatePay() const override { return salary() + unitsProduced_ * bonusPerUnit_; }
};

// Инженер
class Engineer : public Employee {
    std::string specialization_;
    int solvedIncidents_ = 0;
public:
    Engineer(const std::string& name, int id, double salary, const std::string& spec)
        : Employee(name, id, salary), specialization_(spec) {}
    bool canService(const std::string& area) const { return area == specialization_; }
    void closeIncident() { ++solvedIncidents_; }
    double calculatePay() const override { return salary() + solvedIncidents_ * 100.0; }
};

// Рабочая смена
class Shift {
    std::string title_;
    int startHour_;
    int endHour_;
    std::vector<const Employee*> members_;
public:
    Shift(const std::string& title, int start, int end) : title_(title), startHour_(start), endHour_(end) {
        if (start < 0 || end > 24 || start >= end) throw InvalidDataException("неверное время смены");
    }
    const std::string& title() const { return title_; }
    int startHour() const { return startHour_; }
    int endHour() const { return endHour_; }
    bool contains(const Employee& e) const {
        return std::find(members_.begin(), members_.end(), &e) != members_.end();
    }
    void assign(const Employee& e) {
        if (contains(e)) throw ShiftConflictException(e.name() + " уже в смене " + title_);
        members_.push_back(&e);
    }
    bool overlaps(const Shift& other) const {
        return startHour_ < other.endHour_ && other.startHour_ < endHour_;
    }
    int duration() const { return endHour_ - startHour_; }
};

// График смен
class ShiftSchedule {
    std::vector<Shift*> shifts_;
public:
    void addShift(Shift& s) { shifts_.push_back(&s); }
    void scheduleEmployee(const Employee& e, Shift& target) {
        for (const Shift* s : shifts_)
            if (s->contains(e) && s->overlaps(target)) throw ShiftConflictException("пересечение смен у " + e.name());
        target.assign(e);
    }
    int hoursFor(const Employee& e) const {
        int total = 0;
        for (const Shift* s : shifts_)
            if (s->contains(e)) total += s->duration();
        return total;
    }
};

// Учебный курс
class TrainingCourse {
    std::string skill_;
    int requiredHours_;
    int validityYears_;
public:
    TrainingCourse(const std::string& skill, int hours, int years)
        : skill_(skill), requiredHours_(hours), validityYears_(years) {}
    bool certify(Employee& e, int attendedHours, int year) const {
        if (attendedHours < requiredHours_) return false;
        e.addCertificate(Certificate(skill_, year + validityYears_));
        return true;
    }
};

// Пропуск на территорию
class AccessCard {
    const Employee* owner_;
    std::set<std::string> zones_;
    bool blocked_ = false;
public:
    explicit AccessCard(const Employee& owner) : owner_(&owner) {}
    void grant(const std::string& zone) { zones_.insert(zone); }
    void block() { blocked_ = true; }
    void enter(const std::string& zone) const {
        if (blocked_ || zones_.count(zone) == 0)
            throw AccessDeniedException(owner_->name() + " не имеет доступа в зону " + zone);
    }
};
