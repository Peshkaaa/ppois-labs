#include "hotel_console.hpp"
#include "console_io.hpp"

using namespace cli;

ConsoleApp::ConsoleApp()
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

void ConsoleApp::run() {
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

void ConsoleApp::seed() {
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

void ConsoleApp::addRoom(int number, int floor, RoomType& type, Floor& floorObject) {
    rooms_.push_back(std::make_unique<Room>(number, floor, type));
    floorObject.addRoom(*rooms_.back());
}

Guest& ConsoleApp::createGuest(int id, const std::string& first, const std::string& last, int age,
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

void ConsoleApp::addMenuItem(const std::string& name, long long priceCents, const std::string& category,
                             bool available) {
    auto item = std::make_unique<MenuItem>(name, Money(priceCents), category);
    if (!available) item->markUnavailable();
    MenuItem& reference = *item;
    menuItems_.push_back(std::move(item));
    menu_.addItem(reference);
}

Room& ConsoleApp::findRoom(int number) { return hotel_.findRoom(number); }

Employee& ConsoleApp::findEmployee(int id) {
    for (const auto& employee : employees_) {
        if (employee->employeeId() == id) return *employee;
    }
    throw InvalidDataException("сотрудник не найден: " + std::to_string(id));
}

Housekeeper& ConsoleApp::findHousekeeper(int id) {
    for (Housekeeper* housekeeper : housekeepers_) {
        if (housekeeper->employeeId() == id) return *housekeeper;
    }
    throw InvalidDataException("горничная не найдена: " + std::to_string(id));
}

Invoice& ConsoleApp::findInvoice(int id) {
    for (const auto& invoice : invoices_) {
        if (invoice->invoiceId() == id) return *invoice;
    }
    throw InvalidDataException("счёт не найден: " + std::to_string(id));
}

ShuttleTransfer& ConsoleApp::findTransfer(int number) {
    if (number < 1 || number > static_cast<int>(shuttleTransfers_.size())) {
        throw InvalidDataException("трансфер не найден: " + std::to_string(number));
    }
    return *shuttleTransfers_[static_cast<std::size_t>(number - 1)];
}

Complaint& ConsoleApp::findComplaint(int number) {
    if (number < 1 || number > static_cast<int>(complaints_.size())) {
        throw InvalidDataException("жалоба не найдена: " + std::to_string(number));
    }
    return *complaints_[static_cast<std::size_t>(number - 1)];
}

LostItem& ConsoleApp::findLostItem(int number) {
    if (number < 1 || number > static_cast<int>(lostItems_.size())) {
        throw InvalidDataException("забытая вещь не найдена: " + std::to_string(number));
    }
    return *lostItems_[static_cast<std::size_t>(number - 1)];
}

InventoryItem& ConsoleApp::findInventoryItem(int number) {
    if (number < 1 || number > static_cast<int>(inventory_.size())) {
        throw InvalidDataException("позиция склада не найдена: " + std::to_string(number));
    }
    return inventory_[static_cast<std::size_t>(number - 1)];
}

void ConsoleApp::printMainMenu() {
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

void ConsoleApp::showReport() {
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

void ConsoleApp::changeDay() {
    const int newDay = askInt("Новый текущий день");
    if (newDay < 0) throw InvalidDataException("день не может быть отрицательным");
    currentDay_ = newDay;
    std::cout << "Текущий день: " << Date(currentDay_).label() << "\n";
}
