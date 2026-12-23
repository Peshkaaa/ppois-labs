#pragma once
#include <string>
#include "exceptions.hpp"

// Денежная сумма в центах
class Money {
    long long cents_;
public:
    explicit Money(long long cents = 0) : cents_(cents) {
        if (cents < 0) throw InvalidDataException("сумма не может быть отрицательной");
    }
    long long cents() const { return cents_; }
    Money add(const Money& other) const { return Money(cents_ + other.cents_); }
    Money subtract(const Money& other) const {
        if (other.cents_ > cents_) throw InvalidDataException("отрицательный результат вычитания");
        return Money(cents_ - other.cents_);
    }
    Money multiply(int factor) const {
        if (factor < 0) throw InvalidDataException("множитель не может быть отрицательным");
        return Money(cents_ * factor);
    }
    Money percentOf(int percent) const {
        if (percent < 0 || percent > 100) throw InvalidDataException("процент вне диапазона 0..100");
        return Money(cents_ * percent / 100);
    }
    bool isZero() const { return cents_ == 0; }
    bool isNegative() const { return cents_ < 0; }
    std::string format() const {
        const long long units = cents_ / 100;
        const long long fraction = cents_ % 100;
        return std::to_string(units) + "." + (fraction < 10 ? "0" : "") + std::to_string(fraction);
    }
};

// День, пронумерованный от начала работы системы
class Date {
    int dayNumber_;
public:
    explicit Date(int dayNumber = 0) : dayNumber_(dayNumber) {
        if (dayNumber < 0) throw InvalidDataException("номер дня не может быть отрицательным");
    }
    int dayNumber() const { return dayNumber_; }
    bool operator==(const Date& other) const { return dayNumber_ == other.dayNumber_; }
    Date plusDays(int days) const { return Date(dayNumber_ + days); }
    int daysTo(const Date& other) const { return other.dayNumber_ - dayNumber_; }
    bool isBefore(const Date& other) const { return dayNumber_ < other.dayNumber_; }
    bool isAfter(const Date& other) const { return dayNumber_ > other.dayNumber_; }
    std::string label() const { return "день " + std::to_string(dayNumber_); }
};

// Период проживания или брони [start, end)
class DateRange {
    Date start_;
    Date end_;
public:
    DateRange(const Date& start, const Date& end) : start_(start), end_(end) {
        if (!start_.isBefore(end_)) throw InvalidDateRangeException("начало должно быть раньше конца");
    }
    const Date& start() const { return start_; }
    const Date& end() const { return end_; }
    int nights() const { return start_.daysTo(end_); }
    bool overlaps(const DateRange& other) const {
        return start_.isBefore(other.end_) && other.start_.isBefore(end_);
    }
    bool contains(const Date& day) const {
        return !day.isBefore(start_) && day.isBefore(end_);
    }
};

// Адрес гостиницы
class Address {
    std::string street_;
    std::string city_;
    std::string country_;
    std::string postalCode_;
public:
    Address(const std::string& street, const std::string& city, const std::string& country,
            const std::string& postalCode)
        : street_(street), city_(city), country_(country), postalCode_(postalCode) {
        if (street_.empty() || city_.empty() || country_.empty() || postalCode_.empty())
            throw InvalidDataException("неполный адрес");
    }
    const std::string& city() const { return city_; }
    std::string formatted() const { return street_ + ", " + postalCode_ + " " + city_ + ", " + country_; }
    bool sameCity(const Address& other) const { return city_ == other.city_ && country_ == other.country_; }
};

// Контактные данные человека
class ContactInfo {
    std::string phone_;
    std::string email_;
public:
    ContactInfo(const std::string& phone, const std::string& email) : phone_(phone), email_(email) {
        const auto at = email_.find('@');
        if (at == std::string::npos || at == 0 || at + 1 >= email_.size())
            throw InvalidDataException("некорректный email");
        if (phone_.size() < 7) throw InvalidDataException("слишком короткий телефон");
    }
    const std::string& phone() const { return phone_; }
    const std::string& email() const { return email_; }
    std::string emailDomain() const { return email_.substr(email_.find('@') + 1); }
    std::string maskedPhone() const {
        return std::string(phone_.size() - 3, '*') + phone_.substr(phone_.size() - 3);
    }
    bool sameEmailDomain(const ContactInfo& other) const { return emailDomain() == other.emailDomain(); }
};
