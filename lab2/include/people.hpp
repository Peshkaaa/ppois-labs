#pragma once
#include <algorithm>
#include <string>
#include <vector>
#include "common.hpp"

// Уровень лояльности гостя
enum class LoyaltyTier { Standard, Silver, Gold };

// Человек с именем и контактами
class Person {
    std::string firstName_;
    std::string lastName_;
    int age_;
    ContactInfo contact_;
public:
    Person(const std::string& first, const std::string& last, int age, const ContactInfo& contact)
        : firstName_(first), lastName_(last), age_(age), contact_(contact) {
        if (first.empty() || last.empty()) throw InvalidDataException("пустое имя");
        if (age < 0 || age > 120) throw InvalidDataException("неверный возраст");
    }
    virtual ~Person() = default;
    const std::string& firstName() const { return firstName_; }
    const std::string& lastName() const { return lastName_; }
    int age() const { return age_; }
    const ContactInfo& contact() const { return contact_; }
    std::string fullName() const { return firstName_ + " " + lastName_; }
    bool isAdult() const { return age_ >= 18; }
    std::string initials() const {
        return std::string(1, firstName_.front()) + std::string(1, lastName_.front());
    }
    virtual std::string describe() const { return "Человек: " + fullName(); }
};

// Паспортные данные гостя
class PassportData {
    std::string number_;
    std::string country_;
    Date expiry_;
public:
    PassportData(const std::string& number, const std::string& country, const Date& expiry)
        : number_(number), country_(country), expiry_(expiry) {
        if (number_.empty() || country_.empty()) throw InvalidDataException("неполные паспортные данные");
    }
    const std::string& number() const { return number_; }
    const std::string& country() const { return country_; }
    const Date& expiry() const { return expiry_; }
    bool isExpiredOn(const Date& day) const { return expiry_.isBefore(day); }
    void ensureValidOn(const Date& day) const {
        if (isExpiredOn(day)) throw ExpiredDocumentException(number_);
    }
    std::string maskedNumber() const {
        if (number_.size() <= 4) return std::string(number_.size(), '*');
        return std::string(number_.size() - 4, '*') + number_.substr(number_.size() - 4);
    }
};

// Карта лояльности с баллами и скидкой
class LoyaltyCard {
    std::string cardNumber_;
    int points_ = 0;
    LoyaltyTier tier_ = LoyaltyTier::Standard;
    void refreshTier() {
        if (points_ >= 2000) tier_ = LoyaltyTier::Gold;
        else if (points_ >= 500) tier_ = LoyaltyTier::Silver;
        else tier_ = LoyaltyTier::Standard;
    }
public:
    explicit LoyaltyCard(const std::string& cardNumber) : cardNumber_(cardNumber) {
        if (cardNumber_.empty()) throw InvalidDataException("пустой номер карты");
    }
    const std::string& cardNumber() const { return cardNumber_; }
    int points() const { return points_; }
    LoyaltyTier tier() const { return tier_; }
    void earnPoints(int amount) {
        if (amount <= 0) throw InvalidDataException("начисление должно быть положительным");
        points_ += amount;
        refreshTier();
    }
    void redeemPoints(int amount) {
        if (amount <= 0 || amount > points_) throw InvalidDataException("недостаточно баллов");
        points_ -= amount;
        refreshTier();
    }
    int discountPercent() const {
        if (tier_ == LoyaltyTier::Gold) return 10;
        if (tier_ == LoyaltyTier::Silver) return 5;
        return 0;
    }
    std::string tierName() const {
        if (tier_ == LoyaltyTier::Gold) return "Gold";
        if (tier_ == LoyaltyTier::Silver) return "Silver";
        return "Standard";
    }
};

// Гость гостиницы
class Guest : public Person {
    int guestId_;
    PassportData passport_;
    LoyaltyCard* loyaltyCard_;
    std::vector<std::string> preferences_;
public:
    Guest(const Person& base, int guestId, const PassportData& passport, LoyaltyCard& card)
        : Person(base), guestId_(guestId), passport_(passport), loyaltyCard_(&card) {
        if (guestId <= 0) throw InvalidDataException("неверный id гостя");
    }
    int guestId() const { return guestId_; }
    const PassportData& passport() const { return passport_; }
    LoyaltyCard& loyaltyCard() const { return *loyaltyCard_; }
    const std::vector<std::string>& preferences() const { return preferences_; }
    void addPreference(const std::string& preference) {
        if (preference.empty()) throw InvalidDataException("пустое предпочтение");
        if (!hasPreference(preference)) preferences_.push_back(preference);
    }
    bool hasPreference(const std::string& preference) const {
        return std::find(preferences_.begin(), preferences_.end(), preference) != preferences_.end();
    }
    bool isVip() const { return loyaltyCard_->tier() == LoyaltyTier::Gold; }
    int discountPercent() const { return loyaltyCard_->discountPercent(); }
    void earnPointsForStay(int nights) {
        if (nights <= 0) throw InvalidDataException("число ночей должно быть положительным");
        loyaltyCard_->earnPoints(nights * 50);
    }
    std::string describe() const override {
        return "Гость: " + fullName() + " #" + std::to_string(guestId_);
    }
};

// Сотрудник гостиницы
class Employee : public Person {
    int employeeId_;
    std::string position_;
    Money salary_;
    Date hireDate_;
    bool onDuty_ = false;
public:
    Employee(const Person& base, int employeeId, const std::string& position, const Money& salary,
             const Date& hireDate)
        : Person(base), employeeId_(employeeId), position_(position), salary_(salary), hireDate_(hireDate) {
        if (employeeId <= 0 || position_.empty()) throw InvalidDataException("неверные данные сотрудника");
    }
    int employeeId() const { return employeeId_; }
    const std::string& position() const { return position_; }
    Money salary() const { return salary_; }
    bool isOnDuty() const { return onDuty_; }
    void raiseSalary(int percent) {
        if (percent <= 0 || percent > 100) throw InvalidDataException("неверный процент повышения");
        salary_ = salary_.add(salary_.percentOf(percent));
    }
    void startShift() {
        if (onDuty_) throw InvalidStatusTransitionException("сотрудник уже на смене");
        onDuty_ = true;
    }
    void endShift() {
        if (!onDuty_) throw InvalidStatusTransitionException("сотрудник не на смене");
        onDuty_ = false;
    }
    int daysEmployed(const Date& today) const {
        const int days = hireDate_.daysTo(today);
        return days < 0 ? 0 : days;
    }
    virtual Money calculatePay() const { return salary_; }
    std::string describe() const override { return "Сотрудник: " + fullName() + " (" + position_ + ")"; }
};

// Администратор стойки регистрации
class Receptionist : public Employee {
    std::vector<std::string> languages_;
    int deskNumber_;
public:
    Receptionist(const Employee& base, int deskNumber) : Employee(base), deskNumber_(deskNumber) {
        if (deskNumber <= 0) throw InvalidDataException("неверный номер стойки");
        languages_.push_back("русский");
    }
    int deskNumber() const { return deskNumber_; }
    bool speaksLanguage(const std::string& language) const {
        return std::find(languages_.begin(), languages_.end(), language) != languages_.end();
    }
    void addLanguage(const std::string& language) {
        if (language.empty()) throw InvalidDataException("пустой язык");
        if (!speaksLanguage(language)) languages_.push_back(language);
    }
    void assignDesk(int newDeskNumber) {
        if (newDeskNumber <= 0) throw InvalidDataException("неверный номер стойки");
        deskNumber_ = newDeskNumber;
    }
};

// Менеджер с подчинёнными и бюджетом на бонусы
class Manager : public Employee {
    std::string department_;
    Money bonusBudget_;
    std::vector<const Employee*> subordinates_;
public:
    Manager(const Employee& base, const std::string& department, const Money& bonusBudget)
        : Employee(base), department_(department), bonusBudget_(bonusBudget) {
        if (department_.empty()) throw InvalidDataException("пустой отдел");
    }
    const std::string& department() const { return department_; }
    Money bonusBudget() const { return bonusBudget_; }
    void addSubordinate(const Employee& employee) {
        if (manages(employee)) throw InvalidDataException("сотрудник уже в подчинении");
        subordinates_.push_back(&employee);
    }
    int teamSize() const { return static_cast<int>(subordinates_.size()); }
    bool manages(const Employee& employee) const {
        for (const Employee* e : subordinates_)
            if (e->employeeId() == employee.employeeId()) return true;
        return false;
    }
    Money awardBonus(const Employee& employee, const Money& bonus) {
        if (!manages(employee)) throw InvalidDataException("сотрудник не в подчинении");
        if (bonus.cents() > bonusBudget_.cents()) throw InsufficientFundsException("бюджет бонусов");
        bonusBudget_ = bonusBudget_.subtract(bonus);
        return bonus;
    }
};
