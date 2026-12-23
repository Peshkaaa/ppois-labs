#include "hotel_console.hpp"
#include "console_io.hpp"

using namespace cli;

void ConsoleApp::diningMenu() {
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

void ConsoleApp::showMenuItems() {
    std::cout << "\nМеню «" << restaurant_.name() << "» — " << menu_.title() << ":\n";
    for (std::size_t index = 0; index < menuItems_.size(); ++index) {
        const MenuItem& item = *menuItems_[index];
        std::cout << "  " << (index + 1) << ". " << item.name()
                  << " [" << item.category() << "] — " << item.price().format()
                  << " (с налогом " << item.priceWithTax(tax_).format() << ")"
                  << (item.isAvailable() ? "" : " — НЕТ В НАЛИЧИИ") << "\n";
    }
}

void ConsoleApp::showTables() {
    std::cout << "\nСтолики (свободно: " << restaurant_.freeTableCount()
              << ", самый большой: " << restaurant_.largestTable() << " мест):\n";
    for (const Table& table : restaurant_.tables()) {
        std::cout << "  №" << table.number() << " | мест: " << table.seats()
                  << " | " << (table.isReserved() ? "занят" : "свободен") << "\n";
    }
}

void ConsoleApp::seatRestaurantParty() {
    const int guests = askInt("Количество гостей");
    const int tableNumber = restaurant_.seatParty(guests);
    std::cout << "Забронирован столик №" << tableNumber
              << ". Свободных столиков осталось: " << restaurant_.freeTableCount() << "\n";
}

void ConsoleApp::releaseRestaurantTable() {
    const int tableNumber = askInt("Номер столика");
    restaurant_.releaseTable(tableNumber);
    std::cout << "Столик №" << tableNumber << " освобождён.\n";
}

void ConsoleApp::orderRoomService() {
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

void ConsoleApp::assignWaiterTable() {
    const int tableNumber = askInt("Номер столика");
    waiter_->assignTable(tableNumber);
    std::cout << "Столик №" << tableNumber << " закреплён за официантом "
              << waiter_->fullName() << ".\n";
}

void ConsoleApp::addWaiterTip() {
    const Money tip = askMoney("Сумма чаевых");
    if (tip.isZero()) throw InvalidDataException("сумма чаевых должна быть положительной");
    waiter_->addTip(tip);
    std::cout << "Чаевые официанта: " << waiter_->tips().format() << "\n";
}

void ConsoleApp::showWaiterPay() {
    std::cout << "Официант " << waiter_->fullName()
              << ": оклад " << waiter_->salary().format()
              << ", чаевые " << waiter_->tips().format()
              << ", к выплате " << waiter_->calculatePay().format() << "\n";
}

void ConsoleApp::facilitiesMenu() {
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

void ConsoleApp::showParking() {
    std::cout << "\nПарковка (свободно мест: " << parking_.freeSpots() << "):\n";
    for (const ParkingSpot& spot : parking_.spots()) {
        std::cout << "  №" << spot.number() << " | "
                  << (spot.isFree() ? "свободно" : "занято: " + spot.plate()) << "\n";
    }
}

void ConsoleApp::parkCar() {
    const std::string plate = askText("Номер автомобиля");
    const int spotNumber = parking_.parkCar(plate);
    std::cout << "Автомобиль припаркован на месте №" << spotNumber
              << ". Свободно мест: " << parking_.freeSpots() << "\n";
}

void ConsoleApp::releaseParkingSpot() {
    const int spotNumber = askInt("Номер места");
    const int days = askInt("Количество дней стоянки");
    const Money fee = parking_.releaseSpot(spotNumber, days);
    std::cout << "Место №" << spotNumber << " освобождено. Стоимость стоянки: "
              << fee.format() << ". Свободно мест: " << parking_.freeSpots() << "\n";
}

void ConsoleApp::bookConferenceHall() {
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

void ConsoleApp::showSpaTreatments() {
    std::cout << "\nСпа-процедуры:\n";
    for (std::size_t index = 0; index < spaTreatments_.size(); ++index) {
        const SpaTreatment& treatment = *spaTreatments_[index];
        std::cout << "  " << (index + 1) << ". " << treatment.name()
                  << " | " << treatment.durationMinutes() << " мин"
                  << " | " << treatment.price().format()
                  << " (со скидкой гостя при записи)\n";
    }
}

void ConsoleApp::bookSpaTreatment() {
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

void ConsoleApp::requestShuttle() {
    Guest& guest = hotel_.findGuest(askInt("ID гостя"));
    const std::string destination = askText("Направление (например, Аэропорт)");
    const Money price = askMoney("Стоимость трансфера");
    shuttleTransfers_.push_back(std::make_unique<ShuttleTransfer>(guest, destination, price));
    std::cout << "Создан трансфер №" << shuttleTransfers_.size() << " (ожидает подтверждения)\n";
}

void ConsoleApp::showShuttles() {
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

void ConsoleApp::changeShuttleStatus() {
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

void ConsoleApp::addShuttleToInvoice() {
    showShuttles();
    if (shuttleTransfers_.empty()) return;
    const ShuttleTransfer& transfer = findTransfer(askInt("Номер трансфера"));
    Invoice& invoice = findInvoice(askInt("Номер счёта"));
    invoice.addItem(transfer.toInvoiceItem());
    std::cout << "Трансфер добавлен в счёт №" << invoice.invoiceId()
              << ". Итого: " << invoice.total().format()
              << ", остаток: " << invoice.balanceDue().format() << "\n";
}
