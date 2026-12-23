#pragma once
#include <string>
#include "people.hpp"

// Отзыв гостя
class Review {
    Guest* guest_;
    int rating_;
    std::string text_;
    Date date_;
public:
    Review(Guest& guest, int rating, const std::string& text, const Date& date)
        : guest_(&guest), rating_(rating), text_(text), date_(date) {
        if (rating_ < 1 || rating_ > 5) throw InvalidDataException("оценка вне диапазона 1..5");
        if (text_.empty()) throw InvalidDataException("пустой текст отзыва");
    }
    int rating() const { return rating_; }
    bool isPositive() const { return rating_ >= 4; }
    std::string summary() const {
        return guest_->fullName() + ": " + std::to_string(rating_) + "/5 (" + date_.label() + ") — " + text_;
    }
};

// Уведомление гостю
class Notification {
    Guest* recipient_;
    std::string message_;
    bool sent_ = false;
public:
    Notification(Guest& recipient, const std::string& message)
        : recipient_(&recipient), message_(message) {
        if (message_.empty()) throw InvalidDataException("пустое уведомление");
    }
    bool isSent() const { return sent_; }
    void send() {
        if (sent_) throw InvalidStatusTransitionException("уведомление уже отправлено");
        sent_ = true;
    }
    std::string preview() const {
        return message_.size() <= 20 ? message_ : message_.substr(0, 20) + "...";
    }
};

// Жалоба гостя
class Complaint {
    Guest* guest_;
    std::string description_;
    bool resolved_ = false;
    Money compensation_;
    Manager* manager_ = nullptr;
public:
    Complaint(Guest& guest, const std::string& description)
        : guest_(&guest), description_(description), compensation_(0) {
        if (description_.empty()) throw InvalidDataException("пустое описание жалобы");
    }
    bool isOpen() const { return !resolved_; }
    const std::string& description() const { return description_; }
    Money compensation() const { return compensation_; }
    bool needsEscalation() const { return !resolved_ && manager_ == nullptr; }
    void escalateTo(Manager& manager) {
        if (resolved_) throw InvalidStatusTransitionException("жалоба уже решена");
        if (manager_ != nullptr) throw InvalidStatusTransitionException("жалоба уже передана менеджеру");
        manager_ = &manager;
    }
    void resolve(const Money& amount) {
        if (resolved_) throw InvalidStatusTransitionException("жалоба уже решена");
        if (manager_ == nullptr) throw InvalidStatusTransitionException("сначала нужен менеджер");
        resolved_ = true;
        compensation_ = amount;
    }
};
