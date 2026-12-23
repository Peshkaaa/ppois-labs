#pragma once
#include <string>
#include "people.hpp"
#include "rooms.hpp"

// Правила отмены брони
class CancellationPolicy {
    int freeCancelDays_;
    int penaltyPercent_;
public:
    CancellationPolicy(int freeCancelDays, int penaltyPercent)
        : freeCancelDays_(freeCancelDays), penaltyPercent_(penaltyPercent) {
        if (freeCancelDays_ < 0) throw InvalidDataException("число дней бесплатной отмены отрицательное");
        if (penaltyPercent_ < 0 || penaltyPercent_ > 100) throw InvalidDataException("штраф вне диапазона 0..100");
    }
    int freeCancelDays() const { return freeCancelDays_; }
    int penaltyPercent() const { return penaltyPercent_; }
    bool isFreeCancel(const Date& arrival, const Date& cancelDate) const {
        return cancelDate.daysTo(arrival) >= freeCancelDays_;
    }
    Money penaltyFor(const Money& total, const Date& arrival, const Date& cancelDate) const {
        if (isFreeCancel(arrival, cancelDate)) return Money(0);
        return total.percentOf(penaltyPercent_);
    }
};

// Промокод на скидку
class PromoCode {
    std::string code_;
    int discountPercent_;
    DateRange validity_;
    int usesLeft_;
public:
    PromoCode(const std::string& code, int discountPercent, const DateRange& validity, int usesLeft)
        : code_(code), discountPercent_(discountPercent), validity_(validity), usesLeft_(usesLeft) {
        if (code_.empty()) throw InvalidDataException("пустой промокод");
        if (discountPercent_ <= 0 || discountPercent_ > 100) throw InvalidDataException("неверная скидка");
        if (usesLeft_ < 0) throw InvalidDataException("отрицательное число использований");
    }
    const std::string& code() const { return code_; }
    int usesLeft() const { return usesLeft_; }
    bool isValidOn(const Date& day) const { return usesLeft_ > 0 && validity_.contains(day); }
    Money discountFor(const Money& total) const { return total.percentOf(discountPercent_); }
    Money redeem(const Date& day, const Money& total) {
        if (!isValidOn(day)) throw InvalidPromoCodeException(code_);
        --usesLeft_;
        return discountFor(total);
    }
};

// Сезонная надбавка к тарифу
class SeasonalRate {
    std::string name_;
    DateRange period_;
    int multiplierPercent_;
public:
    SeasonalRate(const std::string& name, const DateRange& period, int multiplierPercent)
        : name_(name), period_(period), multiplierPercent_(multiplierPercent) {
        if (name_.empty()) throw InvalidDataException("пустое название сезона");
        if (multiplierPercent_ <= 0 || multiplierPercent_ > 100) throw InvalidDataException("неверная надбавка");
    }
    const std::string& name() const { return name_; }
    bool appliesOn(const Date& day) const { return period_.contains(day); }
    Money adjust(const Money& base) const { return base.percentOf(multiplierPercent_); }
    Money applyIfActive(const Money& base, const Date& day) const {
        return appliesOn(day) ? base.add(adjust(base)) : base;
    }
};

// Статус брони
enum class ReservationStatus { Pending, Confirmed, CheckedIn, CheckedOut, Cancelled };

// Бронирование номера
class Reservation {
    int id_;
    Guest* guest_;
    Room* room_;
    DateRange stay_;
    ReservationStatus status_ = ReservationStatus::Pending;
    int guestCount_;
    void moveTo(ReservationStatus expected, ReservationStatus target) {
        if (status_ != expected)
            throw InvalidStatusTransitionException(statusName() + " -> " + "следующий статус");
        status_ = target;
    }
public:
    Reservation(int id, Guest& guest, Room& room, const DateRange& stay, int guestCount)
        : id_(id), guest_(&guest), room_(&room), stay_(stay), guestCount_(guestCount) {
        if (id <= 0 || guestCount <= 0) throw InvalidDataException("неверные параметры брони");
        if (!room.type().canHost(guestCount_)) throw CapacityExceededException("номер не вмещает гостей");
    }
    int id() const { return id_; }
    Guest& guest() const { return *guest_; }
    Room& room() const { return *room_; }
    const DateRange& stay() const { return stay_; }
    ReservationStatus status() const { return status_; }
    void confirm() { moveTo(ReservationStatus::Pending, ReservationStatus::Confirmed); }
    void checkIn() { moveTo(ReservationStatus::Confirmed, ReservationStatus::CheckedIn); }
    void checkOut() { moveTo(ReservationStatus::CheckedIn, ReservationStatus::CheckedOut); }
    Money cancel(const Date& today, const CancellationPolicy& policy) {
        if (status_ == ReservationStatus::CheckedIn || !isActive())
            throw CancellationNotAllowedException("бронь " + std::to_string(id_));
        status_ = ReservationStatus::Cancelled;
        return policy.penaltyFor(totalCost(), stay_.start(), today);
    }
    Money totalCost() const { return room_->ratePerNight().multiply(stay_.nights()); }
    bool isActive() const {
        return status_ != ReservationStatus::Cancelled && status_ != ReservationStatus::CheckedOut;
    }
    bool overlapsWith(const DateRange& range) const { return stay_.overlaps(range); }
    std::string statusName() const {
        if (status_ == ReservationStatus::Confirmed) return "подтверждена";
        if (status_ == ReservationStatus::CheckedIn) return "заселён";
        if (status_ == ReservationStatus::CheckedOut) return "выехал";
        if (status_ == ReservationStatus::Cancelled) return "отменена";
        return "ожидает подтверждения";
    }
};

// Запись о заселении
class CheckInRecord {
    Reservation* reservation_;
    Receptionist* receptionist_;
    Date date_;
public:
    CheckInRecord(Reservation& reservation, Receptionist& receptionist, const Date& date)
        : reservation_(&reservation), receptionist_(&receptionist), date_(date) {}
    void verifyDocuments() const {
        reservation_->guest().passport().ensureValidOn(reservation_->stay().end());
    }
    KeyCard performCheckIn(const std::string& cardId) {
        if (!receptionist_->isOnDuty())
            throw EmployeeNotAvailableException(receptionist_->fullName() + " не на смене");
        verifyDocuments();
        Room& room = reservation_->room();
        if (!room.isAvailable()) throw RoomNotAvailableException("номер " + std::to_string(room.number()));
        reservation_->checkIn();
        room.occupy();
        return KeyCard(cardId, room, reservation_->stay());
    }
};

// Запись о выселении
class CheckOutRecord {
    Reservation* reservation_;
    Date date_;
    Money extraCharges_;
public:
    CheckOutRecord(Reservation& reservation, const Date& date)
        : reservation_(&reservation), date_(date), extraCharges_(0) {}
    Money extraCharges() const { return extraCharges_; }
    void addExtraCharge(const Money& charge) { extraCharges_ = extraCharges_.add(charge); }
    Money finalAmount() const { return reservation_->totalCost().add(extraCharges_); }
    bool wasLate() const { return date_.isAfter(reservation_->stay().end()); }
    Money performCheckOut() {
        reservation_->checkOut();
        reservation_->room().release();
        return finalAmount();
    }
};
