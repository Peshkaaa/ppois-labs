#pragma once
#include <string>
#include <vector>
#include "billing.hpp"

// Парковочное место
class ParkingSpot {
    int number_;
    bool occupied_ = false;
    std::string plate_;
public:
    explicit ParkingSpot(int number) : number_(number) {
        if (number <= 0) throw InvalidDataException("неверный номер парковочного места");
    }
    int number() const { return number_; }
    bool isFree() const { return !occupied_; }
    const std::string& plate() const { return plate_; }
    void park(const std::string& newPlate) {
        if (occupied_) throw InvalidStatusTransitionException("место уже занято");
        if (newPlate.empty()) throw InvalidDataException("пустой номер автомобиля");
        occupied_ = true;
        plate_ = newPlate;
    }
    void leave() {
        if (!occupied_) throw InvalidStatusTransitionException("место свободно");
        occupied_ = false;
        plate_.clear();
    }
};

// Парковка гостиницы
class Parking {
    std::vector<ParkingSpot> spots_;
    Money dailyFee_;
public:
    explicit Parking(const Money& dailyFee) : dailyFee_(dailyFee) {}
    const std::vector<ParkingSpot>& spots() const { return spots_; }
    void addSpot(const ParkingSpot& spot) { spots_.push_back(spot); }
    int freeSpots() const {
        int count = 0;
        for (const ParkingSpot& spot : spots_) count += spot.isFree();
        return count;
    }
    int parkCar(const std::string& plateNumber) {
        for (ParkingSpot& spot : spots_) {
            if (spot.isFree()) {
                spot.park(plateNumber);
                return spot.number();
            }
        }
        throw InvalidDataException("на парковке нет свободных мест");
    }
    Money feeForDays(int days) const {
        if (days <= 0) throw InvalidDataException("число дней должно быть положительным");
        return dailyFee_.multiply(days);
    }
    Money releaseSpot(int spotNumber, int days) {
        for (ParkingSpot& spot : spots_) {
            if (spot.number() == spotNumber) {
                if (spot.isFree()) throw InvalidStatusTransitionException("место уже свободно");
                const Money fee = feeForDays(days);
                spot.leave();
                return fee;
            }
        }
        throw InvalidDataException("парковочное место не найдено: " + std::to_string(spotNumber));
    }
};

// Конференц-зал
class ConferenceHall {
    std::string name_;
    int capacity_;
    Money hourlyRate_;
public:
    ConferenceHall(const std::string& name, int capacity, const Money& hourlyRate)
        : name_(name), capacity_(capacity), hourlyRate_(hourlyRate) {
        if (name_.empty() || capacity <= 0) throw InvalidDataException("неверные параметры зала");
    }
    const std::string& name() const { return name_; }
    int capacity() const { return capacity_; }
    Money hourlyRate() const { return hourlyRate_; }
    bool fits(int attendees) const { return attendees > 0 && attendees <= capacity_; }
    Money costForHours(int hours) const {
        if (hours <= 0) throw InvalidDataException("число часов должно быть положительным");
        return hourlyRate_.multiply(hours);
    }
};

// Бронирование конференц-зала
class ConferenceBooking {
    ConferenceHall* hall_;
    Guest* organizer_;
    DateRange period_;
    int attendees_;
public:
    ConferenceBooking(ConferenceHall& hall, Guest& organizer, const DateRange& period, int attendees)
        : hall_(&hall), organizer_(&organizer), period_(period), attendees_(attendees) {
        if (!hall_->fits(attendees_)) throw CapacityExceededException("зал не вмещает участников");
    }
    const DateRange& period() const { return period_; }
    Money totalCost(int hoursPerDay) const {
        return hall_->costForHours(hoursPerDay).multiply(period_.nights());
    }
    bool conflictsWith(const ConferenceBooking& other) const {
        return hall_ == other.hall_ && period_.overlaps(other.period_);
    }
};

// Спа-процедура
class SpaTreatment {
    std::string name_;
    int durationMinutes_;
    Money price_;
public:
    SpaTreatment(const std::string& name, int durationMinutes, const Money& price)
        : name_(name), durationMinutes_(durationMinutes), price_(price) {
        if (name_.empty() || durationMinutes_ <= 0) throw InvalidDataException("неверные параметры процедуры");
    }
    const std::string& name() const { return name_; }
    int durationMinutes() const { return durationMinutes_; }
    Money price() const { return price_; }
    Money priceForGuest(const Guest& guest) const {
        return price_.subtract(price_.percentOf(guest.discountPercent()));
    }
    int endMinute(int startMinute) const {
        if (startMinute < 0) throw InvalidDataException("отрицательное время начала");
        return startMinute + durationMinutes_;
    }
};

// Запись на спа-процедуру
class SpaBooking {
    SpaTreatment* treatment_;
    Guest* guest_;
    int startMinute_;
public:
    SpaBooking(SpaTreatment& treatment, Guest& guest, int startMinute)
        : treatment_(&treatment), guest_(&guest), startMinute_(startMinute) {
        if (startMinute_ < 0) throw InvalidDataException("отрицательное время начала");
    }
    int startMinute() const { return startMinute_; }
    int endMinute() const { return treatment_->endMinute(startMinute_); }
    bool overlaps(const SpaBooking& other) const {
        return startMinute_ < other.endMinute() && other.startMinute_ < endMinute();
    }
    Money cost() const { return treatment_->priceForGuest(*guest_); }
};

// Трансфер из аэропорта
class ShuttleTransfer {
    Guest* guest_;
    std::string destination_;
    Money price_;
    bool confirmed_ = false;
public:
    ShuttleTransfer(Guest& guest, const std::string& destination, const Money& price)
        : guest_(&guest), destination_(destination), price_(price) {
        if (destination_.empty()) throw InvalidDataException("пустое направление трансфера");
    }
    const Guest& guest() const { return *guest_; }
    const std::string& destination() const { return destination_; }
    Money price() const { return price_; }
    bool isConfirmed() const { return confirmed_; }
    void confirm() {
        if (confirmed_) throw InvalidStatusTransitionException("трансфер уже подтверждён");
        confirmed_ = true;
    }
    void cancel() {
        if (!confirmed_) throw InvalidStatusTransitionException("трансфер не подтверждён");
        confirmed_ = false;
    }
    InvoiceItem toInvoiceItem() const {
        if (!confirmed_) throw InvalidStatusTransitionException("трансфер не подтверждён");
        return InvoiceItem("Трансфер: " + destination_, price_, 1);
    }
};
