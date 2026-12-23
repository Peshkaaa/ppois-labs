#pragma once
#include <algorithm>
#include <deque>
#include <map>
#include <string>
#include <vector>
#include "booking.hpp"

// График смен сотрудников
class ShiftSchedule {
    int maxShifts_;
    std::map<int, std::vector<Date>> days_;
public:
    explicit ShiftSchedule(int maxShifts) : maxShifts_(maxShifts) {
        if (maxShifts_ <= 0) throw InvalidDataException("лимит смен должен быть положительным");
    }
    void assign(const Employee& employee, const Date& day) {
        if (isWorking(employee.employeeId(), day))
            throw EmployeeNotAvailableException(employee.fullName() + " уже в смене");
        if (shiftsOf(employee.employeeId()) >= maxShifts_)
            throw EmployeeNotAvailableException(employee.fullName() + ": превышен лимит смен");
        days_[employee.employeeId()].push_back(day);
    }
    int shiftsOf(int employeeId) const {
        auto found = days_.find(employeeId);
        return found == days_.end() ? 0 : static_cast<int>(found->second.size());
    }
    bool isWorking(int employeeId, const Date& day) const {
        auto found = days_.find(employeeId);
        if (found == days_.end()) return false;
        const auto& list = found->second;
        return std::find(list.begin(), list.end(), day) != list.end();
    }
    void cancel(const Employee& employee, const Date& day) {
        if (!isWorking(employee.employeeId(), day))
            throw EmployeeNotAvailableException(employee.fullName() + ": смены нет");
        auto& list = days_[employee.employeeId()];
        list.erase(std::find(list.begin(), list.end(), day));
    }
};

// Гостиница: этажи, гости, брони
class Hotel {
    std::string name_;
    Address address_;
    CancellationPolicy policy_;
    std::vector<Floor> floors_;
    std::vector<Guest*> guests_;
    std::deque<Reservation> reservations_;
    int nextReservationId_ = 1;
public:
    Hotel(const std::string& name, const Address& address, const CancellationPolicy& policy)
        : name_(name), address_(address), policy_(policy) {
        if (name_.empty()) throw InvalidDataException("пустое название гостиницы");
    }
    const std::string& name() const { return name_; }
    const Address& address() const { return address_; }
    const CancellationPolicy& policy() const { return policy_; }
    const std::deque<Reservation>& reservations() const { return reservations_; }
    void addFloor(const Floor& floor) { floors_.push_back(floor); }
    void registerGuest(Guest& guest) {
        if (findGuestOrNull(guest.guestId()) != nullptr)
            throw InvalidDataException("гость уже зарегистрирован");
        guests_.push_back(&guest);
    }
    Guest& findGuest(int guestId) const {
        Guest* guest = findGuestOrNull(guestId);
        if (guest == nullptr) throw GuestNotFoundException("гость " + std::to_string(guestId));
        return *guest;
    }
    std::vector<Room*> allRooms() const {
        std::vector<Room*> result;
        for (const Floor& floor : floors_)
            result.insert(result.end(), floor.rooms().begin(), floor.rooms().end());
        return result;
    }
    Room& findRoom(int roomNumber) const {
        for (Room* room : allRooms())
            if (room->number() == roomNumber) return *room;
        throw RoomNotFoundException("номер " + std::to_string(roomNumber));
    }
    bool isRoomFree(const Room& room, const DateRange& range) const {
        if (!room.isAvailable()) return false;
        for (const Reservation& item : reservations_)
            if (item.isActive() && item.room().number() == room.number() && item.overlapsWith(range))
                return false;
        return true;
    }
    Room& findFreeRoom(int guests, const DateRange& range) const {
        for (Room* room : allRooms())
            if (room->type().canHost(guests) && isRoomFree(*room, range)) return *room;
        throw RoomNotAvailableException("нет свободного номера на выбранные даты");
    }
    Reservation& book(int guestId, int guestCount, const DateRange& range) {
        Guest& guest = findGuest(guestId);
        Room& room = findFreeRoom(guestCount, range);
        reservations_.emplace_back(nextReservationId_, guest, room, range, guestCount);
        ++nextReservationId_;
        return reservations_.back();
    }
    Reservation& findReservation(int reservationId) const {
        for (const Reservation& item : reservations_)
            if (item.id() == reservationId)
                return const_cast<Reservation&>(item);
        throw ReservationNotFoundException("бронь " + std::to_string(reservationId));
    }
    Money cancelReservation(int reservationId, const Date& today) {
        return findReservation(reservationId).cancel(today, policy_);
    }
    int roomCount() const { return static_cast<int>(allRooms().size()); }
private:
    Guest* findGuestOrNull(int guestId) const {
        for (Guest* guest : guests_)
            if (guest->guestId() == guestId) return guest;
        return nullptr;
    }
};

// Отчёт о загрузке гостиницы
class OccupancyReport {
    Hotel* hotel_;
    Date date_;
public:
    OccupancyReport(Hotel& hotel, const Date& date) : hotel_(&hotel), date_(date) {}
    int bookedRooms() const {
        int count = 0;
        for (const Reservation& item : hotel_->reservations())
            if (item.isActive() && item.stay().contains(date_)) ++count;
        return count;
    }
    int occupancyPercent() const {
        const int total = hotel_->roomCount();
        return total == 0 ? 0 : bookedRooms() * 100 / total;
    }
    Money expectedRevenue() const {
        Money total;
        for (const Reservation& item : hotel_->reservations())
            if (item.isActive()) total = total.add(item.totalCost());
        return total;
    }
};
