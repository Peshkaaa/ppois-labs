#pragma once

#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "billing.hpp"
#include "booking.hpp"
#include "common.hpp"
#include "dining.hpp"
#include "facilities.hpp"
#include "feedback.hpp"
#include "housekeeping.hpp"
#include "hotel.hpp"
#include "people.hpp"
#include "rooms.hpp"

class ConsoleApp {
public:
    ConsoleApp();
    void run();

private:
    // --- Ядро приложения и демо-данные ---
    void seed();
    void addRoom(int number, int floor, RoomType& type, Floor& floorObject);
    Guest& createGuest(int id, const std::string& first, const std::string& last, int age,
                       const std::string& phone, const std::string& email,
                       const std::string& passportNumber, const std::string& country,
                       int expiryDay, int points);
    void addMenuItem(const std::string& name, long long priceCents,
                     const std::string& category, bool available = true);
    Room& findRoom(int number);
    Employee& findEmployee(int id);
    Housekeeper& findHousekeeper(int id);
    Invoice& findInvoice(int id);
    ShuttleTransfer& findTransfer(int number);
    Complaint& findComplaint(int number);
    LostItem& findLostItem(int number);
    InventoryItem& findInventoryItem(int number);
    void printMainMenu();
    void showReport();
    void changeDay();

    // --- Стойка регистрации: номера, гости, брони, счета ---
    void roomsMenu();
    void showRooms();
    void showFreeRooms();
    void showRoomTypes();
    void sendRoomToMaintenance();
    void markRoomAvailable();
    void guestsMenu();
    void showGuests();
    void registerGuest();
    void addGuestPreference();
    void earnGuestPoints();
    void redeemGuestPoints();
    void bookingsMenu();
    void showReservations();
    void createBooking();
    void confirmBooking();
    void checkInBooking();
    void checkOutBooking();
    void cancelBooking();
    void billingMenu();
    void showInvoices();
    void createInvoice();
    void addInvoiceItem();
    void addReservationCharge();
    void payInvoice();
    void applyDeposit();
    void refundPayment();

    // --- Ресторан, парковка, конференц-зал, спа и трансфер ---
    void diningMenu();
    void showMenuItems();
    void showTables();
    void seatRestaurantParty();
    void releaseRestaurantTable();
    void orderRoomService();
    void assignWaiterTable();
    void addWaiterTip();
    void showWaiterPay();
    void facilitiesMenu();
    void showParking();
    void parkCar();
    void releaseParkingSpot();
    void bookConferenceHall();
    void showSpaTreatments();
    void bookSpaTreatment();
    void requestShuttle();
    void showShuttles();
    void changeShuttleStatus();
    void addShuttleToInvoice();

    // --- Персонал, хозяйственная служба, отзывы и жалобы ---
    void staffMenu();
    void showEmployees();
    void startEmployeeShift();
    void endEmployeeShift();
    void scheduleEmployee();
    void cancelEmployeeSchedule();
    void showEmployeeShifts();
    void raiseEmployeeSalary();
    void awardEmployeeBonus();
    void addReceptionistLanguage();
    void housekeepingMenu();
    void showRoomsForService();
    void completeCleaning();
    void resolveMaintenance();
    void showInventory();
    void consumeInventory();
    void restockInventory();
    void showLostItems();
    void addLostItem();
    void claimLostItem();
    void feedbackMenu();
    void addReview();
    void showReviews();
    void sendNotification();
    void addComplaint();
    void showComplaints();
    void escalateComplaint();
    void resolveComplaint();

    Hotel hotel_;
    TaxRule tax_;
    Menu menu_;
    Restaurant restaurant_;
    Parking parking_;
    ConferenceHall hall_;
    SeasonalRate highSeason_;
    ShiftSchedule schedule_;

    std::vector<std::unique_ptr<RoomType>> roomTypes_;
    std::vector<std::unique_ptr<Room>> rooms_;
    std::vector<std::unique_ptr<LoyaltyCard>> loyaltyCards_;
    std::vector<std::unique_ptr<Guest>> guests_;
    std::vector<std::unique_ptr<Employee>> employees_;
    std::vector<std::unique_ptr<MenuItem>> menuItems_;
    std::vector<std::unique_ptr<Invoice>> invoices_;
    std::vector<std::unique_ptr<ConferenceBooking>> conferenceBookings_;
    std::vector<std::unique_ptr<SpaTreatment>> spaTreatments_;
    std::vector<std::unique_ptr<SpaBooking>> spaBookings_;
    std::vector<std::unique_ptr<ShuttleTransfer>> shuttleTransfers_;
    std::vector<InventoryItem> inventory_;
    std::vector<std::unique_ptr<LostItem>> lostItems_;
    std::vector<std::unique_ptr<Review>> reviews_;
    std::vector<std::unique_ptr<Complaint>> complaints_;
    std::vector<Housekeeper*> housekeepers_;

    Receptionist* receptionist_ = nullptr;
    Manager* manager_ = nullptr;
    Waiter* waiter_ = nullptr;
    Technician* technician_ = nullptr;

    int currentDay_ = 10;
    int nextGuestId_ = 4;
    int nextInvoiceId_ = 2;
    int nextPaymentId_ = 2;
    int nextMaintenanceId_ = 1;
};
