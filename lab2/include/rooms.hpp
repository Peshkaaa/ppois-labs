#pragma once
#include <algorithm>
#include <memory>
#include <string>
#include <vector>
#include "common.hpp"

// Удобство номера (завтрак, Wi-Fi, ...)
class Amenity {
    std::string name_;
    Money dailyCharge_;
public:
    Amenity(const std::string& name, const Money& dailyCharge) : name_(name), dailyCharge_(dailyCharge) {
        if (name_.empty()) throw InvalidDataException("пустое название удобства");
    }
    const std::string& name() const { return name_; }
    Money dailyCharge() const { return dailyCharge_; }
    bool isComplimentary() const { return dailyCharge_.isZero(); }
    Money chargeForNights(int nights) const {
        if (nights <= 0) throw InvalidDataException("число ночей должно быть положительным");
        return dailyCharge_.multiply(nights);
    }
    std::string describe() const { return name_ + " (" + dailyCharge_.format() + "/ночь)"; }
};

// Тип кровати
enum class BedKind { Single, Double, King };

// Кровать в номере
class Bed {
    BedKind kind_;
    int capacity_;
public:
    Bed(BedKind kind, int capacity) : kind_(kind), capacity_(capacity) {
        if (capacity <= 0) throw InvalidDataException("вместимость кровати должна быть положительной");
    }
    BedKind kind() const { return kind_; }
    int capacity() const { return capacity_; }
    bool fitsGuests(int guests) const { return guests > 0 && guests <= capacity_; }
    std::string kindName() const {
        if (kind_ == BedKind::King) return "King";
        if (kind_ == BedKind::Double) return "Double";
        return "Single";
    }
};

// Категория номера
class RoomType {
    std::string name_;
    int capacity_;
    Money baseRate_;
    std::vector<Bed> beds_;
    std::vector<Amenity> amenities_;
public:
    RoomType(const std::string& name, int capacity, const Money& baseRate)
        : name_(name), capacity_(capacity), baseRate_(baseRate) {
        if (name_.empty() || capacity <= 0) throw InvalidDataException("неверные параметры категории номера");
    }
    const std::string& name() const { return name_; }
    int capacity() const { return capacity_; }
    Money baseRate() const { return baseRate_; }
    void addBed(const Bed& bed) { beds_.push_back(bed); }
    void addAmenity(const Amenity& amenity) { amenities_.push_back(amenity); }
    int totalBedCapacity() const {
        int total = 0;
        for (const Bed& bed : beds_) total += bed.capacity();
        return total;
    }
    Money amenitiesDailyCost() const {
        Money total;
        for (const Amenity& amenity : amenities_) total = total.add(amenity.dailyCharge());
        return total;
    }
    bool hasAmenity(const std::string& amenityName) const {
        return std::any_of(amenities_.begin(), amenities_.end(),
                           [&](const Amenity& a) { return a.name() == amenityName; });
    }
    bool canHost(int guests) const { return guests > 0 && guests <= capacity_; }
    Money nightlyRate() const { return baseRate_.add(amenitiesDailyCost()); }
};

// Состояние номера
enum class RoomStatus { Available, Occupied, Cleaning, Maintenance };

// Гостиничный номер
class Room {
    int number_;
    int floor_;
    RoomType* type_;
    RoomStatus status_ = RoomStatus::Available;
public:
    Room(int number, int floor, RoomType& type) : number_(number), floor_(floor), type_(&type) {
        if (number <= 0 || floor <= 0) throw InvalidDataException("неверный номер или этаж");
    }
    int number() const { return number_; }
    int floor() const { return floor_; }
    RoomType& type() const { return *type_; }
    RoomStatus status() const { return status_; }
    bool isAvailable() const { return status_ == RoomStatus::Available; }
    void occupy() {
        if (status_ != RoomStatus::Available) throw RoomNotAvailableException("номер " + std::to_string(number_));
        status_ = RoomStatus::Occupied;
    }
    void release() {
        if (status_ != RoomStatus::Occupied)
            throw InvalidStatusTransitionException("номер не занят");
        status_ = RoomStatus::Cleaning;
    }
    void markAvailable() {
        if (status_ == RoomStatus::Occupied)
            throw InvalidStatusTransitionException("нельзя освободить занятый номер");
        status_ = RoomStatus::Available;
    }
    void sendToMaintenance() {
        if (status_ == RoomStatus::Occupied)
            throw InvalidStatusTransitionException("нельзя отправить занятый номер в ремонт");
        status_ = RoomStatus::Maintenance;
    }
    Money ratePerNight() const { return type_->nightlyRate(); }
    std::string statusName() const {
        if (status_ == RoomStatus::Occupied) return "занят";
        if (status_ == RoomStatus::Cleaning) return "уборка";
        if (status_ == RoomStatus::Maintenance) return "ремонт";
        return "свободен";
    }
};

// Этаж с номерами
class Floor {
    int number_;
    std::vector<Room*> rooms_;
public:
    explicit Floor(int number) : number_(number) {
        if (number <= 0) throw InvalidDataException("неверный номер этажа");
    }
    int number() const { return number_; }
    const std::vector<Room*>& rooms() const { return rooms_; }
    void addRoom(Room& room) {
        if (room.floor() != number_) throw InvalidDataException("номер расположен на другом этаже");
        if (std::find(rooms_.begin(), rooms_.end(), &room) != rooms_.end())
            throw InvalidDataException("номер уже добавлен на этаж");
        rooms_.push_back(&room);
    }
    Room* findRoom(int roomNumber) const {
        for (Room* room : rooms_)
            if (room->number() == roomNumber) return room;
        throw RoomNotFoundException("номер " + std::to_string(roomNumber));
    }
    std::vector<Room*> availableRooms() const {
        std::vector<Room*> result;
        for (Room* room : rooms_)
            if (room->isAvailable()) result.push_back(room);
        return result;
    }
    int occupiedCount() const {
        int count = 0;
        for (const Room* room : rooms_) count += room->status() == RoomStatus::Occupied;
        return count;
    }
};

// Электронный ключ от номера
class KeyCard {
    std::string cardId_;
    Room* room_;
    DateRange validity_;
    bool active_ = true;
public:
    KeyCard(const std::string& cardId, Room& room, const DateRange& validity)
        : cardId_(cardId), room_(&room), validity_(validity) {
        if (cardId_.empty()) throw InvalidDataException("пустой id ключ-карты");
    }
    const std::string& cardId() const { return cardId_; }
    const DateRange& validity() const { return validity_; }
    bool isActive() const { return active_; }
    bool isValidOn(const Date& day) const { return active_ && validity_.contains(day); }
    bool opens(const Room& room, const Date& day) const {
        return isValidOn(day) && room_ == &room;
    }
    void deactivate() { active_ = false; }
    void extend(const Date& newEnd) {
        if (!active_) throw InvalidStatusTransitionException("ключ деактивирован");
        validity_ = DateRange(validity_.start(), newEnd);
    }
};
