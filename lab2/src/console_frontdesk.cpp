#include "hotel_console.hpp"
#include "console_io.hpp"

using namespace cli;

void ConsoleApp::roomsMenu() {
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

void ConsoleApp::showRooms() {
    std::cout << "\nНомера гостиницы:\n";
    for (const auto& roomPtr : rooms_) {
        const Room& room = *roomPtr;
        std::cout << "  " << room.number() << " | этаж " << room.floor()
                  << " | " << room.type().name() << " | " << room.statusName()
                  << " | " << room.ratePerNight().format() << "/ночь\n";
    }
}

void ConsoleApp::showFreeRooms() {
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

void ConsoleApp::showRoomTypes() {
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

void ConsoleApp::sendRoomToMaintenance() {
    Room& room = findRoom(askInt("Номер комнаты"));
    room.sendToMaintenance();
    std::cout << "Номер " << room.number() << " переведён в статус: " << room.statusName() << "\n";
}

void ConsoleApp::markRoomAvailable() {
    Room& room = findRoom(askInt("Номер комнаты"));
    room.markAvailable();
    std::cout << "Номер " << room.number() << " переведён в статус: " << room.statusName() << "\n";
}

void ConsoleApp::guestsMenu() {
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

void ConsoleApp::showGuests() {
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

void ConsoleApp::registerGuest() {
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

void ConsoleApp::addGuestPreference() {
    Guest& guest = hotel_.findGuest(askInt("ID гостя"));
    const std::string preference = askText("Предпочтение");
    guest.addPreference(preference);
    std::cout << "Предпочтение добавлено гостю " << guest.fullName() << ".\n";
}

void ConsoleApp::earnGuestPoints() {
    const Guest& guest = hotel_.findGuest(askInt("ID гостя"));
    guest.loyaltyCard().earnPoints(askInt("Сколько баллов начислить"));
    std::cout << "Баллы начислены: " << guest.loyaltyCard().points()
              << ", уровень: " << guest.loyaltyCard().tierName()
              << ", скидка: " << guest.discountPercent() << "%\n";
}

void ConsoleApp::redeemGuestPoints() {
    const Guest& guest = hotel_.findGuest(askInt("ID гостя"));
    guest.loyaltyCard().redeemPoints(askInt("Сколько баллов списать"));
    std::cout << "Осталось баллов: " << guest.loyaltyCard().points()
              << ", уровень: " << guest.loyaltyCard().tierName()
              << ", скидка: " << guest.discountPercent() << "%\n";
}

void ConsoleApp::bookingsMenu() {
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

void ConsoleApp::showReservations() {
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

void ConsoleApp::createBooking() {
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

void ConsoleApp::confirmBooking() {
    Reservation& reservation = hotel_.findReservation(askInt("Номер брони"));
    reservation.confirm();
    std::cout << "Бронь №" << reservation.id() << " подтверждена.\n";
}

void ConsoleApp::checkInBooking() {
    Reservation& reservation = hotel_.findReservation(askInt("Номер брони"));
    CheckInRecord record(reservation, *receptionist_, Date(currentDay_));
    const KeyCard card = record.performCheckIn("KC-" + std::to_string(reservation.id()));
    std::cout << "Заселён гость: " << reservation.guest().fullName()
              << ", номер: " << reservation.room().number()
              << " (" << reservation.room().statusName() << ")"
              << ", ключ: " << card.cardId()
              << " до " << card.validity().end().label() << "\n";
}

void ConsoleApp::checkOutBooking() {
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

void ConsoleApp::cancelBooking() {
    const int id = askInt("Номер брони");
    const Money penalty = hotel_.cancelReservation(id, Date(currentDay_));
    std::cout << "Бронь №" << id << " отменена. Штраф: " << penalty.format() << "\n";
}

void ConsoleApp::billingMenu() {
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

void ConsoleApp::showInvoices() {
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

void ConsoleApp::createInvoice() {
    Guest& guest = hotel_.findGuest(askInt("ID гостя"));
    const int id = nextInvoiceId_++;
    invoices_.push_back(std::make_unique<Invoice>(id, guest, tax_));
    std::cout << "Создан счёт №" << id << " для " << guest.fullName()
              << " (налог " << tax_.name() << " " << tax_.ratePercent() << "%)\n";
}

void ConsoleApp::addInvoiceItem() {
    Invoice& invoice = findInvoice(askInt("Номер счёта"));
    const std::string description = askText("Описание услуги");
    const Money unitPrice = askMoney("Цена за единицу");
    const int quantity = askInt("Количество");
    invoice.addItem(InvoiceItem(description, unitPrice, quantity));
    std::cout << "Позиция добавлена. Итого: " << invoice.total().format()
              << ", остаток: " << invoice.balanceDue().format() << "\n";
}

void ConsoleApp::addReservationCharge() {
    Invoice& invoice = findInvoice(askInt("Номер счёта"));
    const Reservation& reservation = hotel_.findReservation(askInt("Номер брони"));
    invoice.addItem(InvoiceItem("Проживание по брони #" + std::to_string(reservation.id()),
                                reservation.totalCost(), 1));
    std::cout << "Проживание добавлено в счёт №" << invoice.invoiceId()
              << ". Итого: " << invoice.total().format()
              << ", остаток: " << invoice.balanceDue().format() << "\n";
}

void ConsoleApp::payInvoice() {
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

void ConsoleApp::applyDeposit() {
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

void ConsoleApp::refundPayment() {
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
