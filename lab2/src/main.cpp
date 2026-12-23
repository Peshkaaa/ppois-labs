#include <algorithm>
#include <cctype>
#include <cstddef>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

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

namespace {

struct InputEnded {};

std::string trim(const std::string& value) {
    std::size_t begin = 0;
    while (begin < value.size() && std::isspace(static_cast<unsigned char>(value[begin])) != 0) {
        ++begin;
    }
    std::size_t end = value.size();
    while (end > begin && std::isspace(static_cast<unsigned char>(value[end - 1])) != 0) {
        --end;
    }
    return value.substr(begin, end - begin);
}

bool parseCents(const std::string& input, long long& result) {
    std::string text = trim(input);
    if (text.empty()) return false;
    std::replace(text.begin(), text.end(), ',', '.');
    const std::size_t dot = text.find('.');
    if (dot != std::string::npos && text.find('.', dot + 1) != std::string::npos) return false;

    const std::string whole = dot == std::string::npos ? text : text.substr(0, dot);
    const std::string fraction = dot == std::string::npos ? std::string() : text.substr(dot + 1);
    if (whole.empty() || whole.size() > 9 || fraction.size() > 2) return false;

    long long wholeValue = 0;
    for (char ch : whole) {
        if (ch < '0' || ch > '9') return false;
        wholeValue = wholeValue * 10 + (ch - '0');
    }
    long long fractionValue = 0;
    for (char ch : fraction) {
        if (ch < '0' || ch > '9') return false;
        fractionValue = fractionValue * 10 + (ch - '0');
    }
    if (fraction.size() == 1) fractionValue *= 10;
    result = wholeValue * 100 + fractionValue;
    return true;
}

std::string formatClock(int minutes) {
    if (minutes < 0) return "?";
    const int hours = minutes / 60;
    const int mins = minutes % 60;
    return (hours < 10 ? "0" : "") + std::to_string(hours) + ":" +
           (mins < 10 ? "0" : "") + std::to_string(mins);
}

}  // namespace

class ConsoleApp {
public:
    ConsoleApp()
        : hotel_("Гранд Отель",
                 Address("Независимости 1", "Минск", "Беларусь", "220000"),
                 CancellationPolicy(3, 50)),
          tax_("НДС", 20),
          menu_("Основное меню"),
          restaurant_("Гостиный двор", menu_),
          parking_(Money(800)),
          hall_("Большой зал", 30, Money(5000)),
          highSeason_("Высокий сезон", DateRange(Date(10), Date(20)), 25),
          schedule_(5) {
        seed();
    }

    void run() {
        std::cout << "=============================================\n"
                  << "  " << hotel_.name() << " — консольная система управления\n"
                  << "=============================================\n"
                  << "Загружены демонстрационные данные. Текущий день: " << currentDay_ << ".\n";
        bool running = true;
        while (running) {
            printMainMenu();
            try {
                switch (askInt("Выберите пункт")) {
                    case 0: running = false; break;
                    case 1: roomsMenu(); break;
                    case 2: guestsMenu(); break;
                    case 3: bookingsMenu(); break;
                    case 4: billingMenu(); break;
                    case 5: diningMenu(); break;
                    case 6: facilitiesMenu(); break;
                    case 7: staffMenu(); break;
                    case 8: housekeepingMenu(); break;
                    case 9: feedbackMenu(); break;
                    case 10: showReport(); break;
                    case 11: changeDay(); break;
                    default: std::cout << "Неизвестный пункт меню.\n";
                }
            } catch (const InputEnded&) {
                std::cout << "\nВвод завершён. Выход из программы.\n";
                running = false;
            } catch (const HotelException& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            }
        }
        std::cout << "До встречи!\n";
    }

private:
    void seed() {
        auto standard = std::make_unique<RoomType>("Стандарт", 2, Money(10000));
        standard->addBed(Bed(BedKind::Double, 2));
        standard->addAmenity(Amenity("Завтрак", Money(1500)));
        roomTypes_.push_back(std::move(standard));

        auto suite = std::make_unique<RoomType>("Люкс", 4, Money(20000));
        suite->addBed(Bed(BedKind::King, 2));
        suite->addBed(Bed(BedKind::Double, 2));
        suite->addAmenity(Amenity("Завтрак", Money(1500)));
        suite->addAmenity(Amenity("Мини-бар", Money(500)));
        roomTypes_.push_back(std::move(suite));

        RoomType& standardType = *roomTypes_[0];
        RoomType& suiteType = *roomTypes_[1];
        Floor firstFloor(1);
        Floor secondFloor(2);
        addRoom(101, 1, standardType, firstFloor);
        addRoom(102, 1, standardType, firstFloor);
        addRoom(103, 1, suiteType, firstFloor);
        addRoom(201, 2, standardType, secondFloor);
        addRoom(202, 2, standardType, secondFloor);
        addRoom(203, 2, suiteType, secondFloor);
        hotel_.addFloor(firstFloor);
        hotel_.addFloor(secondFloor);

        createGuest(1, "Иван", "Иванов", 28, "+375293334455", "ivan@mail.by",
                    "AB1234567", "BY", 700, 0);
        createGuest(2, "Мария", "Козлова", 35, "+375294445566", "maria@mail.by",
                    "CD7654321", "BY", 800, 2500);
        createGuest(3, "Пётр", "Сидоров", 41, "+375291112233", "petr@mail.by",
                    "EF1122334", "BY", 900, 600);
        hotel_.findGuest(2).addPreference("высокий этаж");

        auto rec = std::make_unique<Receptionist>(
            Employee(Person("Анна", "Петрова", 30, ContactInfo("+375297771122", "anna@hotel.by")),
                     1, "Администратор", Money(200000), Date(0)),
            1);
        rec->addLanguage("английский");
        rec->startShift();
        receptionist_ = rec.get();
        employees_.push_back(std::move(rec));

        auto waiter = std::make_unique<Waiter>(
            Employee(Person("Сергей", "Орлов", 24, ContactInfo("+375295556677", "sergey@hotel.by")),
                     3, "Официант", Money(150000), Date(0)));
        waiter->startShift();
        waiter_ = waiter.get();
        employees_.push_back(std::move(waiter));

        auto housekeeper1 = std::make_unique<Housekeeper>(
            Employee(Person("Елена", "Соколова", 45, ContactInfo("+375296667788", "elena@hotel.by")),
                     4, "Горничная", Money(140000), Date(0)),
            1);
        housekeeper1->startShift();
        housekeepers_.push_back(housekeeper1.get());
        employees_.push_back(std::move(housekeeper1));

        auto housekeeper2 = std::make_unique<Housekeeper>(
            Employee(Person("Ольга", "Волкова", 38, ContactInfo("+375297778899", "olga@hotel.by")),
                     5, "Горничная", Money(140000), Date(0)),
            2);
        housekeeper2->startShift();
        housekeepers_.push_back(housekeeper2.get());
        employees_.push_back(std::move(housekeeper2));

        auto technician = std::make_unique<Technician>(
            Employee(Person("Павел", "Морозов", 38, ContactInfo("+375298889900", "pavel@hotel.by")),
                     6, "Техник", Money(170000), Date(0)),
            "сантехника");
        technician->startShift();
        technician_ = technician.get();
        employees_.push_back(std::move(technician));

        auto manager = std::make_unique<Manager>(
            Employee(Person("Олег", "Смирнов", 42, ContactInfo("+375292223344", "oleg@hotel.by")),
                     2, "Управляющий", Money(300000), Date(0)),
            "Служба приёма", Money(50000));
        manager_ = manager.get();
        employees_.push_back(std::move(manager));

        manager_->addSubordinate(*receptionist_);
        manager_->addSubordinate(*waiter_);
        manager_->addSubordinate(*housekeepers_[0]);
        manager_->addSubordinate(*housekeepers_[1]);
        manager_->addSubordinate(*technician_);

        schedule_.assign(*receptionist_, Date(10));
        schedule_.assign(*receptionist_, Date(11));
        schedule_.assign(*waiter_, Date(10));
        schedule_.assign(*housekeepers_[0], Date(10));
        schedule_.assign(*housekeepers_[1], Date(10));
        schedule_.assign(*technician_, Date(10));

        addMenuItem("Борщ", 1200, "суп");
        addMenuItem("Чай", 300, "напиток");
        addMenuItem("Стейк", 2500, "горячее");
        addMenuItem("Десерт", 800, "десерт");
        addMenuItem("Лобстер", 4000, "горячее", false);
        restaurant_.addTable(Table(1, 2));
        restaurant_.addTable(Table(2, 4));
        restaurant_.addTable(Table(3, 6));

        for (int spot = 1; spot <= 5; ++spot) parking_.addSpot(ParkingSpot(spot));
        parking_.parkCar("AB1234-5");

        spaTreatments_.push_back(std::make_unique<SpaTreatment>("Массаж", 60, Money(5000)));
        spaTreatments_.push_back(std::make_unique<SpaTreatment>("Сауна", 90, Money(7000)));
        spaTreatments_.push_back(std::make_unique<SpaTreatment>("Маникюр", 45, Money(2500)));

        inventory_.emplace_back("Полотенца", 20, 5);
        inventory_.emplace_back("Мыло", 15, 4);
        inventory_.emplace_back("Халаты", 4, 2);
        lostItems_.push_back(std::make_unique<LostItem>("Зонт", findRoom(101), Date(8)));
        lostItems_.push_back(std::make_unique<LostItem>("Зарядное устройство", findRoom(102), Date(9)));

        Reservation& first = hotel_.book(3, 1, DateRange(Date(9), Date(11)));
        first.confirm();
        CheckInRecord checkIn(first, *receptionist_, Date(9));
        checkIn.performCheckIn("KC-1");
        Reservation& second = hotel_.book(1, 2, DateRange(Date(10), Date(13)));
        second.confirm();
        hotel_.book(2, 2, DateRange(Date(12), Date(14)));

        auto invoice = std::make_unique<Invoice>(1, hotel_.findGuest(3), tax_);
        invoice->addItem(InvoiceItem("Проживание по брони #1", first.totalCost(), 1));
        invoice->addPayment(Payment(1, Money(10000), PaymentMethod::Card));
        invoices_.push_back(std::move(invoice));
    }

    void addRoom(int number, int floor, RoomType& type, Floor& floorObject) {
        rooms_.push_back(std::make_unique<Room>(number, floor, type));
        floorObject.addRoom(*rooms_.back());
    }

    Guest& createGuest(int id, const std::string& first, const std::string& last, int age,
                       const std::string& phone, const std::string& email,
                       const std::string& passportNumber, const std::string& country,
                       int expiryDay, int points) {
        auto card = std::make_unique<LoyaltyCard>("LC-" + std::to_string(id));
        if (points > 0) card->earnPoints(points);
        const Person person(first, last, age, ContactInfo(phone, email));
        const PassportData passport(passportNumber, country, Date(expiryDay));
        auto guest = std::make_unique<Guest>(person, id, passport, *card);
        Guest& reference = *guest;
        loyaltyCards_.push_back(std::move(card));
        guests_.push_back(std::move(guest));
        hotel_.registerGuest(reference);
        return reference;
    }

    void addMenuItem(const std::string& name, long long priceCents, const std::string& category,
                     bool available = true) {
        auto item = std::make_unique<MenuItem>(name, Money(priceCents), category);
        if (!available) item->markUnavailable();
        MenuItem& reference = *item;
        menuItems_.push_back(std::move(item));
        menu_.addItem(reference);
    }

    static std::string askText(const std::string& prompt) {
        std::cout << prompt << ": " << std::flush;
        std::string line;
        if (!std::getline(std::cin, line)) throw InputEnded{};
        return trim(line);
    }

    static int askInt(const std::string& prompt) {
        while (true) {
            const std::string text = askText(prompt);
            try {
                std::size_t consumed = 0;
                const int value = std::stoi(text, &consumed);
                if (consumed == text.size()) return value;
            } catch (const std::exception&) {
                // Ниже выводится понятное сообщение и ввод повторяется.
            }
            std::cout << "Ошибка: введите целое число.\n";
        }
    }

    static Money askMoney(const std::string& prompt) {
        while (true) {
            long long cents = 0;
            if (parseCents(askText(prompt), cents)) return Money(cents);
            std::cout << "Ошибка: введите сумму, например 150 или 150.50.\n";
        }
    }

    static bool askYesNo(const std::string& prompt) {
        while (true) {
            const std::string answer = askText(prompt + " (да/нет)");
            if (answer == "да" || answer == "д" || answer == "yes" || answer == "y" || answer == "1") return true;
            if (answer == "нет" || answer == "н" || answer == "no" || answer == "n" || answer == "0") return false;
            std::cout << "Ошибка: ответьте «да» или «нет».\n";
        }
    }

    static PaymentMethod askPaymentMethod() {
        while (true) {
            const int method = askInt("Способ оплаты (1 — наличные, 2 — карта, 3 — перевод)");
            if (method == 1) return PaymentMethod::Cash;
            if (method == 2) return PaymentMethod::Card;
            if (method == 3) return PaymentMethod::Transfer;
            std::cout << "Ошибка: выберите 1, 2 или 3.\n";
        }
    }

    Room& findRoom(int number) { return hotel_.findRoom(number); }

    Employee& findEmployee(int id) {
        for (const auto& employee : employees_) {
            if (employee->employeeId() == id) return *employee;
        }
        throw InvalidDataException("сотрудник не найден: " + std::to_string(id));
    }

    Housekeeper& findHousekeeper(int id) {
        for (Housekeeper* housekeeper : housekeepers_) {
            if (housekeeper->employeeId() == id) return *housekeeper;
        }
        throw InvalidDataException("горничная не найдена: " + std::to_string(id));
    }

    Invoice& findInvoice(int id) {
        for (const auto& invoice : invoices_) {
            if (invoice->invoiceId() == id) return *invoice;
        }
        throw InvalidDataException("счёт не найден: " + std::to_string(id));
    }

    ShuttleTransfer& findTransfer(int number) {
        if (number < 1 || number > static_cast<int>(shuttleTransfers_.size())) {
            throw InvalidDataException("трансфер не найден: " + std::to_string(number));
        }
        return *shuttleTransfers_[static_cast<std::size_t>(number - 1)];
    }

    Complaint& findComplaint(int number) {
        if (number < 1 || number > static_cast<int>(complaints_.size())) {
            throw InvalidDataException("жалоба не найдена: " + std::to_string(number));
        }
        return *complaints_[static_cast<std::size_t>(number - 1)];
    }

    LostItem& findLostItem(int number) {
        if (number < 1 || number > static_cast<int>(lostItems_.size())) {
            throw InvalidDataException("забытая вещь не найдена: " + std::to_string(number));
        }
        return *lostItems_[static_cast<std::size_t>(number - 1)];
    }

    InventoryItem& findInventoryItem(int number) {
        if (number < 1 || number > static_cast<int>(inventory_.size())) {
            throw InvalidDataException("позиция склада не найдена: " + std::to_string(number));
        }
        return inventory_[static_cast<std::size_t>(number - 1)];
    }

    void printMainMenu() {
        std::cout << "\n=== " << hotel_.name() << " | текущий день: " << currentDay_ << " ===\n"
                  << " 1. Номера и тарифы\n"
                  << " 2. Гости и лояльность\n"
                  << " 3. Бронирования\n"
                  << " 4. Счета и платежи\n"
                  << " 5. Ресторан и рум-сервис\n"
                  << " 6. Парковка, зал, спа и трансфер\n"
                  << " 7. Персонал и смены\n"
                  << " 8. Хозяйственная служба и склад\n"
                  << " 9. Отзывы, уведомления и жалобы\n"
                  << "10. Отчёт и сводка\n"
                  << "11. Изменить текущий день\n"
                  << " 0. Выход\n";
    }

    void roomsMenu() {
        while (true) {
            std::cout << "\n--- Номера и тарифы ---\n"
                      << "1. Показать все номера\n"
                      << "2. Найти свободные номера на период\n"
                      << "3. Показать категории и тарифы\n"
                      << "4. Отправить номер в ремонт\n"
                      << "5. Вернуть номер в доступные\n"
                      << "0. Назад\n";
            try {
                switch (askInt("Действие")) {
                    case 0: return;
                    case 1: showRooms(); break;
                    case 2: showFreeRooms(); break;
                    case 3: showRoomTypes(); break;
                    case 4: sendRoomToMaintenance(); break;
                    case 5: markRoomAvailable(); break;
                    default: std::cout << "Неизвестный пункт меню.\n";
                }
            } catch (const HotelException& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            }
        }
    }

    void showRooms() {
        std::cout << "\nНомера гостиницы:\n";
        for (const auto& roomPtr : rooms_) {
            const Room& room = *roomPtr;
            std::cout << "  " << room.number() << " | этаж " << room.floor()
                      << " | " << room.type().name() << " | " << room.statusName()
                      << " | " << room.ratePerNight().format() << "/ночь\n";
        }
    }

    void showFreeRooms() {
        const int guestCount = askInt("Количество гостей");
        const int fromDay = askInt("День заезда");
        const int toDay = askInt("День выезда");
        const DateRange range{Date(fromDay), Date(toDay)};
        std::cout << "Свободные номера на " << range.start().label() << " — " << range.end().label() << ":\n";
        int found = 0;
        for (const auto& roomPtr : rooms_) {
            const Room& room = *roomPtr;
            if (room.type().canHost(guestCount) && hotel_.isRoomFree(room, range)) {
                std::cout << "  " << room.number() << " | этаж " << room.floor()
                          << " | " << room.type().name() << " | " << room.ratePerNight().format() << "/ночь\n";
                ++found;
            }
        }
        if (found == 0) std::cout << "  Нет подходящих свободных номеров.\n";
    }

    void showRoomTypes() {
        std::cout << "\nКатегории номеров на " << Date(currentDay_).label()
                  << " (сезон «" << highSeason_.name() << "» действует с дня 10 по 19):\n";
        for (const auto& type : roomTypes_) {
            const Money nightly = type->nightlyRate();
            const Money seasonal = highSeason_.applyIfActive(nightly, Date(currentDay_));
            std::cout << "  " << type->name() << " | до " << type->capacity() << " гостей"
                      << " | мест: " << type->totalBedCapacity()
                      << " | база: " << type->baseRate().format()
                      << " | удобства: " << type->amenitiesDailyCost().format()
                      << " | итог/ночь: " << nightly.format()
                      << " | с сезоном: " << seasonal.format() << "\n";
        }
    }

    void sendRoomToMaintenance() {
        Room& room = findRoom(askInt("Номер комнаты"));
        room.sendToMaintenance();
        std::cout << "Номер " << room.number() << " переведён в статус: " << room.statusName() << "\n";
    }

    void markRoomAvailable() {
        Room& room = findRoom(askInt("Номер комнаты"));
        room.markAvailable();
        std::cout << "Номер " << room.number() << " переведён в статус: " << room.statusName() << "\n";
    }

    void guestsMenu() {
        while (true) {
            std::cout << "\n--- Гости и лояльность ---\n"
                      << "1. Показать гостей\n"
                      << "2. Зарегистрировать гостя\n"
                      << "3. Добавить предпочтение\n"
                      << "4. Начислить баллы\n"
                      << "5. Списать баллы\n"
                      << "0. Назад\n";
            try {
                switch (askInt("Действие")) {
                    case 0: return;
                    case 1: showGuests(); break;
                    case 2: registerGuest(); break;
                    case 3: addGuestPreference(); break;
                    case 4: earnGuestPoints(); break;
                    case 5: redeemGuestPoints(); break;
                    default: std::cout << "Неизвестный пункт меню.\n";
                }
            } catch (const HotelException& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            }
        }
    }

    void showGuests() {
        std::cout << "\nГости:\n";
        for (const auto& guestPtr : guests_) {
            const Guest& guest = *guestPtr;
            std::cout << "  #" << guest.guestId() << " | " << guest.fullName() << " (" << guest.age() << " лет)"
                      << " | " << guest.loyaltyCard().tierName()
                      << ", баллов: " << guest.loyaltyCard().points()
                      << " | скидка: " << guest.discountPercent() << "%"
                      << " | паспорт: " << guest.passport().maskedNumber()
                      << " (" << guest.passport().country() << ", до "
                      << guest.passport().expiry().label() << ")"
                      << (guest.isVip() ? " | VIP" : "") << "\n";
            if (!guest.preferences().empty()) {
                std::cout << "      Предпочтения:";
                for (const std::string& preference : guest.preferences()) {
                    std::cout << " " << preference << ";";
                }
                std::cout << "\n";
            }
        }
    }

    void registerGuest() {
        const std::string firstName = askText("Имя");
        const std::string lastName = askText("Фамилия");
        const int age = askInt("Возраст");
        const std::string phone = askText("Телефон");
        const std::string email = askText("Email");
        const std::string passportNumber = askText("Номер паспорта");
        const std::string country = askText("Страна паспорта");
        const int expiryDay = askInt("Срок действия паспорта (день)");
        const int newId = nextGuestId_;
        auto card = std::make_unique<LoyaltyCard>("LC-" + std::to_string(newId));
        const Person person(firstName, lastName, age, ContactInfo(phone, email));
        const PassportData passport(passportNumber, country, Date(expiryDay));
        auto guest = std::make_unique<Guest>(person, newId, passport, *card);
        Guest& reference = *guest;
        loyaltyCards_.push_back(std::move(card));
        guests_.push_back(std::move(guest));
        hotel_.registerGuest(reference);
        ++nextGuestId_;
        std::cout << "Зарегистрирован гость #" << newId << ": " << reference.fullName()
                  << ", карта LC-" << newId << "\n";
    }

    void addGuestPreference() {
        Guest& guest = hotel_.findGuest(askInt("ID гостя"));
        const std::string preference = askText("Предпочтение");
        guest.addPreference(preference);
        std::cout << "Предпочтение добавлено гостю " << guest.fullName() << ".\n";
    }

    void earnGuestPoints() {
        const Guest& guest = hotel_.findGuest(askInt("ID гостя"));
        guest.loyaltyCard().earnPoints(askInt("Сколько баллов начислить"));
        std::cout << "Баллы начислены: " << guest.loyaltyCard().points()
                  << ", уровень: " << guest.loyaltyCard().tierName()
                  << ", скидка: " << guest.discountPercent() << "%\n";
    }

    void redeemGuestPoints() {
        const Guest& guest = hotel_.findGuest(askInt("ID гостя"));
        guest.loyaltyCard().redeemPoints(askInt("Сколько баллов списать"));
        std::cout << "Осталось баллов: " << guest.loyaltyCard().points()
                  << ", уровень: " << guest.loyaltyCard().tierName()
                  << ", скидка: " << guest.discountPercent() << "%\n";
    }

    void bookingsMenu() {
        while (true) {
            std::cout << "\n--- Бронирования ---\n"
                      << "1. Показать все брони\n"
                      << "2. Создать бронь\n"
                      << "3. Подтвердить бронь\n"
                      << "4. Заселить гостя\n"
                      << "5. Выехать из номера\n"
                      << "6. Отменить бронь\n"
                      << "0. Назад\n";
            try {
                switch (askInt("Действие")) {
                    case 0: return;
                    case 1: showReservations(); break;
                    case 2: createBooking(); break;
                    case 3: confirmBooking(); break;
                    case 4: checkInBooking(); break;
                    case 5: checkOutBooking(); break;
                    case 6: cancelBooking(); break;
                    default: std::cout << "Неизвестный пункт меню.\n";
                }
            } catch (const HotelException& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            }
        }
    }

    void showReservations() {
        std::cout << "\nБрони:\n";
        for (const Reservation& reservation : hotel_.reservations()) {
            std::cout << "  №" << reservation.id() << " | " << reservation.guest().fullName()
                      << " | номер " << reservation.room().number()
                      << " (" << reservation.room().type().name() << ")"
                      << " | " << reservation.stay().start().label()
                      << " — " << reservation.stay().end().label()
                      << " (" << reservation.stay().nights() << " ноч.)"
                      << " | " << reservation.statusName()
                      << " | " << reservation.totalCost().format() << "\n";
        }
    }

    void createBooking() {
        const int guestId = askInt("ID гостя");
        hotel_.findGuest(guestId);
        const int guestCount = askInt("Количество гостей");
        const int fromDay = askInt("День заезда");
        const int toDay = askInt("День выезда");
        const Reservation& reservation = hotel_.book(guestId, guestCount, DateRange(Date(fromDay), Date(toDay)));
        std::cout << "Создана бронь №" << reservation.id()
                  << ": номер " << reservation.room().number()
                  << " (" << reservation.room().type().name() << ")"
                  << ", стоимость " << reservation.totalCost().format() << "\n";
    }

    void confirmBooking() {
        Reservation& reservation = hotel_.findReservation(askInt("Номер брони"));
        reservation.confirm();
        std::cout << "Бронь №" << reservation.id() << " подтверждена.\n";
    }

    void checkInBooking() {
        Reservation& reservation = hotel_.findReservation(askInt("Номер брони"));
        CheckInRecord record(reservation, *receptionist_, Date(currentDay_));
        const KeyCard card = record.performCheckIn("KC-" + std::to_string(reservation.id()));
        std::cout << "Заселён гость: " << reservation.guest().fullName()
                  << ", номер: " << reservation.room().number()
                  << " (" << reservation.room().statusName() << ")"
                  << ", ключ: " << card.cardId()
                  << " до " << card.validity().end().label() << "\n";
    }

    void checkOutBooking() {
        Reservation& reservation = hotel_.findReservation(askInt("Номер брони"));
        const Money extraCharge = askMoney("Дополнительные начисления (0, если нет)");
        CheckOutRecord record(reservation, Date(currentDay_));
        if (!extraCharge.isZero()) record.addExtraCharge(extraCharge);
        const int nights = reservation.stay().nights();
        const Money total = record.performCheckOut();
        reservation.guest().earnPointsForStay(nights);
        std::cout << "Выезд оформлен. Итого: " << total.format()
                  << ", статус номера: " << reservation.room().statusName()
                  << ", баллов у гостя: " << reservation.guest().loyaltyCard().points() << "\n";
    }

    void cancelBooking() {
        const int id = askInt("Номер брони");
        const Money penalty = hotel_.cancelReservation(id, Date(currentDay_));
        std::cout << "Бронь №" << id << " отменена. Штраф: " << penalty.format() << "\n";
    }

    void billingMenu() {
        while (true) {
            std::cout << "\n--- Счета и платежи ---\n"
                      << "1. Показать счета\n"
                      << "2. Создать счёт для гостя\n"
                      << "3. Добавить позицию в счёт\n"
                      << "4. Добавить проживание по брони в счёт\n"
                      << "5. Оплатить счёт\n"
                      << "6. Применить депозит по брони\n"
                      << "7. Оформить возврат по платежу\n"
                      << "0. Назад\n";
            try {
                switch (askInt("Действие")) {
                    case 0: return;
                    case 1: showInvoices(); break;
                    case 2: createInvoice(); break;
                    case 3: addInvoiceItem(); break;
                    case 4: addReservationCharge(); break;
                    case 5: payInvoice(); break;
                    case 6: applyDeposit(); break;
                    case 7: refundPayment(); break;
                    default: std::cout << "Неизвестный пункт меню.\n";
                }
            } catch (const HotelException& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            }
        }
    }

    void showInvoices() {
        std::cout << "\nСчета:\n";
        for (const auto& invoicePtr : invoices_) {
            const Invoice& invoice = *invoicePtr;
            std::cout << "  №" << invoice.invoiceId() << " | " << invoice.guest().fullName()
                      << " | подытог: " << invoice.subtotal().format()
                      << " | налог: " << invoice.taxAmount().format()
                      << " | итого: " << invoice.total().format()
                      << " | оплачено: " << invoice.paidAmount().format()
                      << " | остаток: " << invoice.balanceDue().format()
                      << (invoice.isSettled() ? " | ОПЛАЧЕН" : "") << "\n";
        }
    }

    void createInvoice() {
        Guest& guest = hotel_.findGuest(askInt("ID гостя"));
        const int id = nextInvoiceId_++;
        invoices_.push_back(std::make_unique<Invoice>(id, guest, tax_));
        std::cout << "Создан счёт №" << id << " для " << guest.fullName()
                  << " (налог " << tax_.name() << " " << tax_.ratePercent() << "%)\n";
    }

    void addInvoiceItem() {
        Invoice& invoice = findInvoice(askInt("Номер счёта"));
        const std::string description = askText("Описание услуги");
        const Money unitPrice = askMoney("Цена за единицу");
        const int quantity = askInt("Количество");
        invoice.addItem(InvoiceItem(description, unitPrice, quantity));
        std::cout << "Позиция добавлена. Итого: " << invoice.total().format()
                  << ", остаток: " << invoice.balanceDue().format() << "\n";
    }

    void addReservationCharge() {
        Invoice& invoice = findInvoice(askInt("Номер счёта"));
        const Reservation& reservation = hotel_.findReservation(askInt("Номер брони"));
        invoice.addItem(InvoiceItem("Проживание по брони #" + std::to_string(reservation.id()),
                                    reservation.totalCost(), 1));
        std::cout << "Проживание добавлено в счёт №" << invoice.invoiceId()
                  << ". Итого: " << invoice.total().format()
                  << ", остаток: " << invoice.balanceDue().format() << "\n";
    }

    void payInvoice() {
        Invoice& invoice = findInvoice(askInt("Номер счёта"));
        if (invoice.isSettled()) {
            std::cout << "Счёт уже полностью оплачен.\n";
            return;
        }
        std::cout << "К оплате: " << invoice.balanceDue().format() << "\n";
        const Money amount = askMoney("Сумма платежа");
        const PaymentMethod method = askPaymentMethod();
        const int paymentId = nextPaymentId_;
        invoice.addPayment(Payment(paymentId, amount, method));
        ++nextPaymentId_;
        std::cout << "Платёж №" << paymentId << " принят. Оплачено: " << invoice.paidAmount().format()
                  << ", остаток: " << invoice.balanceDue().format() << "\n";
    }

    void applyDeposit() {
        Reservation& reservation = hotel_.findReservation(askInt("Номер брони"));
        Invoice& invoice = findInvoice(askInt("Номер счёта"));
        const Money amount = askMoney("Сумма депозита");
        Deposit deposit(reservation, amount);
        const int paymentId = nextPaymentId_;
        deposit.applyToInvoice(invoice, paymentId);
        ++nextPaymentId_;
        std::cout << "Депозит " << amount.format() << " зачтён в счёт №" << invoice.invoiceId()
                  << ". Остаток: " << invoice.balanceDue().format() << "\n";
    }

    void refundPayment() {
        const Invoice& invoice = findInvoice(askInt("Номер счёта"));
        const auto& payments = invoice.payments();
        if (payments.empty()) {
            std::cout << "В счёте нет платежей.\n";
            return;
        }
        std::cout << "Платежи счёта №" << invoice.invoiceId() << ":\n";
        for (const Payment& payment : payments) {
            std::cout << "  №" << payment.paymentId() << " | " << payment.amount().format()
                      << " | " << payment.methodName() << "\n";
        }
        const int paymentId = askInt("Номер платежа для возврата");
        const Payment* chosen = nullptr;
        for (const Payment& payment : payments) {
            if (payment.paymentId() == paymentId) {
                chosen = &payment;
                break;
            }
        }
        if (chosen == nullptr) throw InvalidPaymentException("платёж не найден в счёте");
        const Money amount = askMoney("Сумма возврата");
        if (amount.isZero()) throw InvalidPaymentException("сумма возврата должна быть положительной");
        const std::string reason = askText("Причина возврата");
        const Refund refund(*chosen, amount, reason);
        std::cout << "Возврат " << refund.amount().format()
                  << " (" << (refund.isFull() ? "полный" : "частичный") << ")"
                  << ", остаток платежа: " << refund.remainder().format() << "\n";
    }

    void diningMenu() {
        while (true) {
            std::cout << "\n--- Ресторан и рум-сервис ---\n"
                      << "1. Показать меню\n"
                      << "2. Показать столики\n"
                      << "3. Забронировать столик\n"
                      << "4. Освободить столик\n"
                      << "5. Заказать еду в номер\n"
                      << "6. Закрепить столик за официантом\n"
                      << "7. Добавить чаевые\n"
                      << "8. Показать выплату официанта\n"
                      << "0. Назад\n";
            try {
                switch (askInt("Действие")) {
                    case 0: return;
                    case 1: showMenuItems(); break;
                    case 2: showTables(); break;
                    case 3: seatRestaurantParty(); break;
                    case 4: releaseRestaurantTable(); break;
                    case 5: orderRoomService(); break;
                    case 6: assignWaiterTable(); break;
                    case 7: addWaiterTip(); break;
                    case 8: showWaiterPay(); break;
                    default: std::cout << "Неизвестный пункт меню.\n";
                }
            } catch (const HotelException& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            }
        }
    }

    void showMenuItems() {
        std::cout << "\nМеню «" << restaurant_.name() << "» — " << menu_.title() << ":\n";
        for (std::size_t index = 0; index < menuItems_.size(); ++index) {
            const MenuItem& item = *menuItems_[index];
            std::cout << "  " << (index + 1) << ". " << item.name()
                      << " [" << item.category() << "] — " << item.price().format()
                      << " (с налогом " << item.priceWithTax(tax_).format() << ")"
                      << (item.isAvailable() ? "" : " — НЕТ В НАЛИЧИИ") << "\n";
        }
    }

    void showTables() {
        std::cout << "\nСтолики (свободно: " << restaurant_.freeTableCount()
                  << ", самый большой: " << restaurant_.largestTable() << " мест):\n";
        for (const Table& table : restaurant_.tables()) {
            std::cout << "  №" << table.number() << " | мест: " << table.seats()
                      << " | " << (table.isReserved() ? "занят" : "свободен") << "\n";
        }
    }

    void seatRestaurantParty() {
        const int guests = askInt("Количество гостей");
        const int tableNumber = restaurant_.seatParty(guests);
        std::cout << "Забронирован столик №" << tableNumber
                  << ". Свободных столиков осталось: " << restaurant_.freeTableCount() << "\n";
    }

    void releaseRestaurantTable() {
        const int tableNumber = askInt("Номер столика");
        restaurant_.releaseTable(tableNumber);
        std::cout << "Столик №" << tableNumber << " освобождён.\n";
    }

    void orderRoomService() {
        Room& room = findRoom(askInt("Номер комнаты"));
        if (room.status() != RoomStatus::Occupied) {
            throw InvalidStatusTransitionException("рум-сервис доступен только для занятого номера");
        }
        RoomServiceOrder order(room);
        showMenuItems();
        while (true) {
            const int itemNumber = askInt("Номер блюда (0 — завершить заказ)");
            if (itemNumber == 0) break;
            if (itemNumber < 1 || itemNumber > static_cast<int>(menuItems_.size())) {
                std::cout << "Нет такого блюда.\n";
                continue;
            }
            try {
                MenuItem& item = *menuItems_[static_cast<std::size_t>(itemNumber - 1)];
                order.addItem(item);
                std::cout << "Добавлено: " << item.name() << "\n";
            } catch (const HotelException& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            }
        }
        order.assignWaiter(*waiter_);
        order.deliver();
        std::cout << "Заказ доставлен в номер " << room.number()
                  << ", сумма: " << order.total().format() << "\n";
        if (askYesNo("Добавить заказ в счёт")) {
            Invoice& invoice = findInvoice(askInt("Номер счёта"));
            invoice.addItem(order.toInvoiceItem());
            std::cout << "Счёт №" << invoice.invoiceId() << " пополнен. Итого: "
                      << invoice.total().format()
                      << ", остаток: " << invoice.balanceDue().format() << "\n";
        }
    }

    void assignWaiterTable() {
        const int tableNumber = askInt("Номер столика");
        waiter_->assignTable(tableNumber);
        std::cout << "Столик №" << tableNumber << " закреплён за официантом "
                  << waiter_->fullName() << ".\n";
    }

    void addWaiterTip() {
        const Money tip = askMoney("Сумма чаевых");
        if (tip.isZero()) throw InvalidDataException("сумма чаевых должна быть положительной");
        waiter_->addTip(tip);
        std::cout << "Чаевые официанта: " << waiter_->tips().format() << "\n";
    }

    void showWaiterPay() {
        std::cout << "Официант " << waiter_->fullName()
                  << ": оклад " << waiter_->salary().format()
                  << ", чаевые " << waiter_->tips().format()
                  << ", к выплате " << waiter_->calculatePay().format() << "\n";
    }

    void facilitiesMenu() {
        while (true) {
            std::cout << "\n--- Парковка, зал, спа и трансфер ---\n"
                      << " 1. Показать парковку\n"
                      << " 2. Припарковать автомобиль\n"
                      << " 3. Забрать автомобиль с парковки\n"
                      << " 4. Забронировать конференц-зал\n"
                      << " 5. Показать спа-процедуры\n"
                      << " 6. Записаться на спа-процедуру\n"
                      << " 7. Заказать трансфер\n"
                      << " 8. Показать трансферы\n"
                      << " 9. Подтвердить или отменить трансфер\n"
                      << "10. Добавить трансфер в счёт\n"
                      << " 0. Назад\n";
            try {
                switch (askInt("Действие")) {
                    case 0: return;
                    case 1: showParking(); break;
                    case 2: parkCar(); break;
                    case 3: releaseParkingSpot(); break;
                    case 4: bookConferenceHall(); break;
                    case 5: showSpaTreatments(); break;
                    case 6: bookSpaTreatment(); break;
                    case 7: requestShuttle(); break;
                    case 8: showShuttles(); break;
                    case 9: changeShuttleStatus(); break;
                    case 10: addShuttleToInvoice(); break;
                    default: std::cout << "Неизвестный пункт меню.\n";
                }
            } catch (const HotelException& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            }
        }
    }

    void showParking() {
        std::cout << "\nПарковка (свободно мест: " << parking_.freeSpots() << "):\n";
        for (const ParkingSpot& spot : parking_.spots()) {
            std::cout << "  №" << spot.number() << " | "
                      << (spot.isFree() ? "свободно" : "занято: " + spot.plate()) << "\n";
        }
    }

    void parkCar() {
        const std::string plate = askText("Номер автомобиля");
        const int spotNumber = parking_.parkCar(plate);
        std::cout << "Автомобиль припаркован на месте №" << spotNumber
                  << ". Свободно мест: " << parking_.freeSpots() << "\n";
    }

    void releaseParkingSpot() {
        const int spotNumber = askInt("Номер места");
        const int days = askInt("Количество дней стоянки");
        const Money fee = parking_.releaseSpot(spotNumber, days);
        std::cout << "Место №" << spotNumber << " освобождено. Стоимость стоянки: "
                  << fee.format() << ". Свободно мест: " << parking_.freeSpots() << "\n";
    }

    void bookConferenceHall() {
        std::cout << "\nКонференц-зал «" << hall_.name() << "»: до " << hall_.capacity()
                  << " участников, " << hall_.hourlyRate().format() << "/час\n";
        Guest& organizer = hotel_.findGuest(askInt("ID организатора"));
        const int startDay = askInt("День начала");
        const int endDay = askInt("День окончания");
        const int attendees = askInt("Количество участников");
        const int hoursPerDay = askInt("Часов в день");
        auto booking = std::make_unique<ConferenceBooking>(
            hall_, organizer, DateRange(Date(startDay), Date(endDay)), attendees);
        for (const auto& existing : conferenceBookings_) {
            if (booking->conflictsWith(*existing)) {
                throw InvalidStatusTransitionException("зал уже забронирован на эти даты");
            }
        }
        const Money cost = booking->totalCost(hoursPerDay);
        std::cout << "Зал забронирован на дни " << startDay << "—" << endDay
                  << ", участников: " << attendees << ", стоимость: " << cost.format() << "\n";
        conferenceBookings_.push_back(std::move(booking));
    }

    void showSpaTreatments() {
        std::cout << "\nСпа-процедуры:\n";
        for (std::size_t index = 0; index < spaTreatments_.size(); ++index) {
            const SpaTreatment& treatment = *spaTreatments_[index];
            std::cout << "  " << (index + 1) << ". " << treatment.name()
                      << " | " << treatment.durationMinutes() << " мин"
                      << " | " << treatment.price().format()
                      << " (со скидкой гостя при записи)\n";
        }
    }

    void bookSpaTreatment() {
        Guest& guest = hotel_.findGuest(askInt("ID гостя"));
        showSpaTreatments();
        const int treatmentNumber = askInt("Номер процедуры");
        if (treatmentNumber < 1 || treatmentNumber > static_cast<int>(spaTreatments_.size())) {
            throw InvalidDataException("процедура не найдена");
        }
        const int startMinute = askInt("Время начала в минутах от 00:00 (например, 600 = 10:00)");
        if (startMinute < 0 || startMinute >= 24 * 60) {
            throw InvalidDataException("время начала должно быть в пределах 0..1439");
        }
        SpaTreatment& treatment = *spaTreatments_[static_cast<std::size_t>(treatmentNumber - 1)];
        auto booking = std::make_unique<SpaBooking>(treatment, guest, startMinute);
        for (const auto& existing : spaBookings_) {
            if (booking->overlaps(*existing)) {
                throw InvalidStatusTransitionException("время пересекается с другой записью на спа");
            }
        }
        std::cout << "Запись на «" << treatment.name() << "» для " << guest.fullName()
                  << ": " << formatClock(booking->startMinute()) << "—"
                  << formatClock(booking->endMinute())
                  << ", стоимость: " << booking->cost().format() << "\n";
        spaBookings_.push_back(std::move(booking));
    }

    void requestShuttle() {
        Guest& guest = hotel_.findGuest(askInt("ID гостя"));
        const std::string destination = askText("Направление (например, Аэропорт)");
        const Money price = askMoney("Стоимость трансфера");
        shuttleTransfers_.push_back(std::make_unique<ShuttleTransfer>(guest, destination, price));
        std::cout << "Создан трансфер №" << shuttleTransfers_.size() << " (ожидает подтверждения)\n";
    }

    void showShuttles() {
        if (shuttleTransfers_.empty()) {
            std::cout << "Трансферов нет.\n";
            return;
        }
        std::cout << "\nТрансферы:\n";
        for (std::size_t index = 0; index < shuttleTransfers_.size(); ++index) {
            const ShuttleTransfer& transfer = *shuttleTransfers_[index];
            std::cout << "  №" << (index + 1) << " | " << transfer.guest().fullName()
                      << " | " << transfer.destination()
                      << " | " << transfer.price().format()
                      << " | " << (transfer.isConfirmed() ? "подтверждён" : "не подтверждён") << "\n";
        }
    }

    void changeShuttleStatus() {
        showShuttles();
        if (shuttleTransfers_.empty()) return;
        ShuttleTransfer& transfer = findTransfer(askInt("Номер трансфера"));
        const int action = askInt("1 — подтвердить, 2 — отменить");
        if (action == 1) {
            transfer.confirm();
            std::cout << "Трансфер подтверждён.\n";
        } else if (action == 2) {
            transfer.cancel();
            std::cout << "Трансфер отменён.\n";
        } else {
            std::cout << "Неизвестное действие.\n";
        }
    }

    void addShuttleToInvoice() {
        showShuttles();
        if (shuttleTransfers_.empty()) return;
        const ShuttleTransfer& transfer = findTransfer(askInt("Номер трансфера"));
        Invoice& invoice = findInvoice(askInt("Номер счёта"));
        invoice.addItem(transfer.toInvoiceItem());
        std::cout << "Трансфер добавлен в счёт №" << invoice.invoiceId()
                  << ". Итого: " << invoice.total().format()
                  << ", остаток: " << invoice.balanceDue().format() << "\n";
    }

    void staffMenu() {
        while (true) {
            std::cout << "\n--- Персонал и смены ---\n"
                      << "1. Показать сотрудников\n"
                      << "2. Начать смену\n"
                      << "3. Завершить смену\n"
                      << "4. Назначить смену в графике\n"
                      << "5. Отменить смену в графике\n"
                      << "6. Показать число смен сотрудника\n"
                      << "7. Повысить зарплату\n"
                      << "8. Выдать бонус подчинённому\n"
                      << "9. Добавить язык администратору\n"
                      << "0. Назад\n";
            try {
                switch (askInt("Действие")) {
                    case 0: return;
                    case 1: showEmployees(); break;
                    case 2: startEmployeeShift(); break;
                    case 3: endEmployeeShift(); break;
                    case 4: scheduleEmployee(); break;
                    case 5: cancelEmployeeSchedule(); break;
                    case 6: showEmployeeShifts(); break;
                    case 7: raiseEmployeeSalary(); break;
                    case 8: awardEmployeeBonus(); break;
                    case 9: addReceptionistLanguage(); break;
                    default: std::cout << "Неизвестный пункт меню.\n";
                }
            } catch (const HotelException& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            }
        }
    }

    void showEmployees() {
        std::cout << "\nПерсонал (бюджет бонусов менеджера: "
                  << manager_->bonusBudget().format() << "):\n";
        for (const auto& employeePtr : employees_) {
            const Employee& employee = *employeePtr;
            std::cout << "  #" << employee.employeeId() << " | " << employee.describe()
                      << " | на смене: " << (employee.isOnDuty() ? "да" : "нет")
                      << " | к выплате: " << employee.calculatePay().format() << "\n";
        }
    }

    void startEmployeeShift() {
        Employee& employee = findEmployee(askInt("ID сотрудника"));
        employee.startShift();
        std::cout << employee.fullName() << " начал(а) смену.\n";
    }

    void endEmployeeShift() {
        Employee& employee = findEmployee(askInt("ID сотрудника"));
        employee.endShift();
        std::cout << employee.fullName() << " завершил(а) смену.\n";
    }

    void scheduleEmployee() {
        const Employee& employee = findEmployee(askInt("ID сотрудника"));
        const int day = askInt("День смены");
        schedule_.assign(employee, Date(day));
        std::cout << "Смена назначена. Всего смен у сотрудника: "
                  << schedule_.shiftsOf(employee.employeeId()) << "\n";
    }

    void cancelEmployeeSchedule() {
        const Employee& employee = findEmployee(askInt("ID сотрудника"));
        const int day = askInt("День смены");
        schedule_.cancel(employee, Date(day));
        std::cout << "Смена отменена. Осталось смен: "
                  << schedule_.shiftsOf(employee.employeeId()) << "\n";
    }

    void showEmployeeShifts() {
        const Employee& employee = findEmployee(askInt("ID сотрудника"));
        std::cout << employee.fullName() << ": смен в графике "
                  << schedule_.shiftsOf(employee.employeeId())
                  << ", работает в текущий день: "
                  << (schedule_.isWorking(employee.employeeId(), Date(currentDay_)) ? "да" : "нет")
                  << "\n";
    }

    void raiseEmployeeSalary() {
        Employee& employee = findEmployee(askInt("ID сотрудника"));
        employee.raiseSalary(askInt("Процент повышения"));
        std::cout << "Новый оклад " << employee.fullName() << ": "
                  << employee.salary().format() << "\n";
    }

    void awardEmployeeBonus() {
        const Employee& employee = findEmployee(askInt("ID сотрудника"));
        const Money bonus = askMoney("Сумма бонуса");
        manager_->awardBonus(employee, bonus);
        std::cout << "Бонус " << bonus.format() << " выдан: " << employee.fullName()
                  << ". Остаток бюджета: " << manager_->bonusBudget().format() << "\n";
    }

    void addReceptionistLanguage() {
        const std::string language = askText("Язык");
        receptionist_->addLanguage(language);
        std::cout << "Администратор " << receptionist_->fullName() << " (стойка №"
                  << receptionist_->deskNumber() << ") говорит на языке: " << language << "\n";
    }

    void housekeepingMenu() {
        while (true) {
            std::cout << "\n--- Хозяйственная служба и склад ---\n"
                      << "1. Показать номера на уборке и в ремонте\n"
                      << "2. Выполнить уборку номера\n"
                      << "3. Создать и закрыть заявку на ремонт\n"
                      << "4. Показать склад\n"
                      << "5. Списать материал\n"
                      << "6. Пополнить материал\n"
                      << "7. Показать забытые вещи\n"
                      << "8. Добавить забытую вещь\n"
                      << "9. Вернуть забытую вещь\n"
                      << "0. Назад\n";
            try {
                switch (askInt("Действие")) {
                    case 0: return;
                    case 1: showRoomsForService(); break;
                    case 2: completeCleaning(); break;
                    case 3: resolveMaintenance(); break;
                    case 4: showInventory(); break;
                    case 5: consumeInventory(); break;
                    case 6: restockInventory(); break;
                    case 7: showLostItems(); break;
                    case 8: addLostItem(); break;
                    case 9: claimLostItem(); break;
                    default: std::cout << "Неизвестный пункт меню.\n";
                }
            } catch (const HotelException& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            }
        }
    }

    void showRoomsForService() {
        std::cout << "\nНомера на уборке или в ремонте:\n";
        int found = 0;
        for (const auto& roomPtr : rooms_) {
            const Room& room = *roomPtr;
            if (room.status() == RoomStatus::Cleaning || room.status() == RoomStatus::Maintenance) {
                std::cout << "  " << room.number() << " | этаж " << room.floor()
                          << " | " << room.statusName() << "\n";
                ++found;
            }
        }
        if (found == 0) std::cout << "  Таких номеров нет.\n";
    }

    void completeCleaning() {
        std::cout << "Горничные:\n";
        for (const Housekeeper* housekeeper : housekeepers_) {
            std::cout << "  #" << housekeeper->employeeId() << " | " << housekeeper->fullName()
                      << " | этаж " << housekeeper->assignedFloor()
                      << " | выполнено задач: " << housekeeper->tasksDone() << "\n";
        }
        Room& room = findRoom(askInt("Номер комнаты"));
        Housekeeper& housekeeper = findHousekeeper(askInt("ID горничной"));
        CleaningTask task(room, housekeeper);
        task.complete();
        std::cout << "Уборка выполнена. Статус номера: " << room.statusName()
                  << ", задач у горничной: " << housekeeper.tasksDone() << "\n";
    }

    void resolveMaintenance() {
        Room& room = findRoom(askInt("Номер комнаты"));
        const std::string description = askText("Описание поломки");
        const Money repairCost = askMoney("Стоимость ремонта");
        const int id = nextMaintenanceId_;
        MaintenanceRequest request(id, room, description);
        request.assign(*technician_);
        request.resolve(repairCost);
        ++nextMaintenanceId_;
        std::cout << "Заявка №" << id << " закрыта. Статус номера: " << room.statusName()
                  << ", стоимость: " << request.cost().format()
                  << ", закрытых заявок техника: " << technician_->requestsClosed() << "\n";
    }

    void showInventory() {
        std::cout << "\nСклад:\n";
        for (std::size_t index = 0; index < inventory_.size(); ++index) {
            const InventoryItem& item = inventory_[index];
            std::cout << "  " << (index + 1) << ". " << item.name()
                      << " | остаток: " << item.quantity()
                      << " | минимум: " << item.minimumLevel()
                      << (item.needsRestock() ? " | ПОРА ПОПОЛНИТЬ" : "") << "\n";
        }
    }

    void consumeInventory() {
        showInventory();
        InventoryItem& item = findInventoryItem(askInt("Номер позиции"));
        item.consume(askInt("Сколько списать"));
        std::cout << "Остаток «" << item.name() << "»: " << item.quantity() << "\n";
    }

    void restockInventory() {
        showInventory();
        InventoryItem& item = findInventoryItem(askInt("Номер позиции"));
        item.restock(askInt("Сколько добавить"));
        std::cout << "Остаток «" << item.name() << "»: " << item.quantity() << "\n";
    }

    void showLostItems() {
        if (lostItems_.empty()) {
            std::cout << "Забытых вещей нет.\n";
            return;
        }
        std::cout << "\nЗабытые вещи:\n";
        for (std::size_t index = 0; index < lostItems_.size(); ++index) {
            const LostItem& item = *lostItems_[index];
            std::cout << "  " << (index + 1) << ". " << item.description()
                      << " | номер " << item.room().number()
                      << " | найдено: " << item.foundDate().label();
            if (Date(currentDay_).isBefore(item.foundDate())) {
                std::cout << " | хранение: — (текущий день раньше находки)";
            } else {
                std::cout << " | дней хранения: " << item.daysStored(Date(currentDay_))
                          << (item.isExpired(Date(currentDay_)) ? " | ПРОСРОЧЕНО" : "");
            }
            std::cout << (item.isClaimed() ? " | возвращено" : " | ожидает владельца") << "\n";
        }
    }

    void addLostItem() {
        const std::string description = askText("Описание вещи");
        Room& room = findRoom(askInt("Номер комнаты"));
        const int foundDay = askInt("День находки");
        lostItems_.push_back(std::make_unique<LostItem>(description, room, Date(foundDay)));
        std::cout << "Добавлена забытая вещь №" << lostItems_.size() << "\n";
    }

    void claimLostItem() {
        showLostItems();
        if (lostItems_.empty()) return;
        LostItem& item = findLostItem(askInt("Номер вещи"));
        item.claim();
        std::cout << "Вещь «" << item.description() << "» возвращена владельцу.\n";
    }

    void feedbackMenu() {
        while (true) {
            std::cout << "\n--- Отзывы, уведомления и жалобы ---\n"
                      << "1. Оставить отзыв\n"
                      << "2. Показать отзывы\n"
                      << "3. Отправить уведомление гостю\n"
                      << "4. Создать жалобу\n"
                      << "5. Показать жалобы\n"
                      << "6. Эскалировать жалобу менеджеру\n"
                      << "7. Решить жалобу\n"
                      << "0. Назад\n";
            try {
                switch (askInt("Действие")) {
                    case 0: return;
                    case 1: addReview(); break;
                    case 2: showReviews(); break;
                    case 3: sendNotification(); break;
                    case 4: addComplaint(); break;
                    case 5: showComplaints(); break;
                    case 6: escalateComplaint(); break;
                    case 7: resolveComplaint(); break;
                    default: std::cout << "Неизвестный пункт меню.\n";
                }
            } catch (const HotelException& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            }
        }
    }

    void addReview() {
        Guest& guest = hotel_.findGuest(askInt("ID гостя"));
        const int rating = askInt("Оценка (1..5)");
        const std::string text = askText("Текст отзыва");
        reviews_.push_back(std::make_unique<Review>(guest, rating, text, Date(currentDay_)));
        std::cout << "Спасибо за отзыв: " << reviews_.back()->summary() << "\n";
    }

    void showReviews() {
        if (reviews_.empty()) {
            std::cout << "Отзывов пока нет.\n";
            return;
        }
        std::cout << "\nОтзывы:\n";
        for (const auto& review : reviews_) {
            std::cout << "  " << review->summary() << "\n";
        }
    }

    void sendNotification() {
        Guest& guest = hotel_.findGuest(askInt("ID гостя"));
        const std::string message = askText("Текст уведомления");
        Notification notification(guest, message);
        notification.send();
        std::cout << "Уведомление отправлено гостю " << guest.fullName()
                  << ": " << notification.preview() << "\n";
    }

    void addComplaint() {
        Guest& guest = hotel_.findGuest(askInt("ID гостя"));
        const std::string description = askText("Описание жалобы");
        complaints_.push_back(std::make_unique<Complaint>(guest, description));
        std::cout << "Создана жалоба №" << complaints_.size() << "\n";
    }

    void showComplaints() {
        if (complaints_.empty()) {
            std::cout << "Жалоб нет.\n";
            return;
        }
        std::cout << "\nЖалобы:\n";
        for (std::size_t index = 0; index < complaints_.size(); ++index) {
            const Complaint& complaint = *complaints_[index];
            std::cout << "  " << (index + 1) << ". " << complaint.description()
                      << " | " << (complaint.isOpen() ? "открыта" : "решена")
                      << " | компенсация: " << complaint.compensation().format()
                      << (complaint.needsEscalation() ? " | не передана менеджеру" : "")
                      << "\n";
        }
    }

    void escalateComplaint() {
        showComplaints();
        if (complaints_.empty()) return;
        Complaint& complaint = findComplaint(askInt("Номер жалобы"));
        complaint.escalateTo(*manager_);
        std::cout << "Жалоба передана менеджеру " << manager_->fullName() << ".\n";
    }

    void resolveComplaint() {
        showComplaints();
        if (complaints_.empty()) return;
        Complaint& complaint = findComplaint(askInt("Номер жалобы"));
        const Money compensation = askMoney("Сумма компенсации");
        complaint.resolve(compensation);
        std::cout << "Жалоба решена. Компенсация: " << complaint.compensation().format() << "\n";
    }

    void showReport() {
        const OccupancyReport report(hotel_, Date(currentDay_));
        int available = 0;
        int occupied = 0;
        int cleaning = 0;
        int maintenance = 0;
        for (const auto& roomPtr : rooms_) {
            if (roomPtr->status() == RoomStatus::Available) ++available;
            else if (roomPtr->status() == RoomStatus::Occupied) ++occupied;
            else if (roomPtr->status() == RoomStatus::Cleaning) ++cleaning;
            else ++maintenance;
        }
        int activeReservations = 0;
        for (const Reservation& reservation : hotel_.reservations()) {
            if (reservation.isActive()) ++activeReservations;
        }
        int unpaidInvoices = 0;
        Money unpaidAmount(0);
        for (const auto& invoicePtr : invoices_) {
            if (!invoicePtr->isSettled()) {
                ++unpaidInvoices;
                unpaidAmount = unpaidAmount.add(invoicePtr->balanceDue());
            }
        }
        std::cout << "\nСводка на " << Date(currentDay_).label() << ":\n"
                  << "  Номеров: " << hotel_.roomCount()
                  << " (свободно: " << available
                  << ", занято: " << occupied
                  << ", уборка: " << cleaning
                  << ", ремонт: " << maintenance << ")\n"
                  << "  Загрузка на день: " << report.bookedRooms() << " номеров ("
                  << report.occupancyPercent() << "%)\n"
                  << "  Ожидаемая выручка по активным броням: "
                  << report.expectedRevenue().format() << "\n"
                  << "  Гостей: " << guests_.size()
                  << ", активных броней: " << activeReservations << "\n"
                  << "  Неоплаченных счетов: " << unpaidInvoices
                  << ", к оплате: " << unpaidAmount.format() << "\n";
    }

    void changeDay() {
        const int newDay = askInt("Новый текущий день");
        if (newDay < 0) throw InvalidDataException("день не может быть отрицательным");
        currentDay_ = newDay;
        std::cout << "Текущий день: " << Date(currentDay_).label() << "\n";
    }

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

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    try {
        ConsoleApp app;
        app.run();
    } catch (const std::exception& error) {
        std::cout << "Критическая ошибка: " << error.what() << "\n";
        return 1;
    }
    return 0;
}
