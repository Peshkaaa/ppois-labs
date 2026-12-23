#include <iostream>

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

int main() {
    try {
        // Сотрудники и график
        const ContactInfo contact("+375291112233", "staff@hotel.by");
        Person annaPerson("Анна", "Петрова", 30, contact);
        Employee annaBase(annaPerson, 1, "Администратор", Money(200000), Date(0));
        Receptionist receptionist(annaBase, 1);
        receptionist.startShift();
        receptionist.addLanguage("английский");

        Person olegPerson("Олег", "Смирнов", 42, ContactInfo("+375292223344", "manager@hotel.by"));
        Employee olegBase(olegPerson, 2, "Менеджер", Money(300000), Date(0));
        Manager manager(olegBase, "Служба приёма", Money(50000));
        manager.addSubordinate(receptionist);

        ShiftSchedule schedule(5);
        schedule.assign(receptionist, Date(10));
        schedule.assign(receptionist, Date(11));
        schedule.cancel(receptionist, Date(11));

        // Номера и этажи
        RoomType standard("Стандарт", 2, Money(10000));
        standard.addBed(Bed(BedKind::Double, 2));
        standard.addAmenity(Amenity("Завтрак", Money(1500)));

        Room room101(101, 1, standard);
        Room room102(102, 1, standard);
        Room room201(201, 2, standard);
        Room room202(202, 2, standard);
        Floor firstFloor(1);
        firstFloor.addRoom(room101);
        firstFloor.addRoom(room102);
        Floor secondFloor(2);
        secondFloor.addRoom(room201);
        secondFloor.addRoom(room202);

        Address address("Независимости 1", "Минск", "Беларусь", "220000");
        CancellationPolicy policy(3, 50);
        Hotel hotel("Гранд Отель", address, policy);
        hotel.addFloor(firstFloor);
        hotel.addFloor(secondFloor);

        // Гости
        LoyaltyCard card1("LC-1");
        Person person1("Иван", "Иванов", 28, ContactInfo("+375293334455", "ivan@mail.by"));
        Guest guest1(person1, 1, PassportData("AB1234567", "BY", Date(500)), card1);
        LoyaltyCard card2("LC-2");
        card2.earnPoints(2500);
        Person person2("Мария", "Козлова", 35, ContactInfo("+375294445566", "maria@mail.by"));
        Guest guest2(person2, 2, PassportData("CD7654321", "BY", Date(600)), card2);
        guest2.addPreference("тихий номер");
        hotel.registerGuest(guest1);
        hotel.registerGuest(guest2);

        // Бронирование, заселение, выселение
        const DateRange stay(Date(10), Date(13));
        Reservation& reservation = hotel.book(1, 2, stay);
        reservation.confirm();
        CheckInRecord checkIn(reservation, receptionist, Date(10));
        KeyCard keyCard = checkIn.performCheckIn("KC-101");
        std::cout << "Заселён гость: " << reservation.guest().describe() << "\n"
                  << "Номер: " << reservation.room().number() << " (" << reservation.room().statusName() << ")\n"
                  << "Ключ " << keyCard.cardId() << " выдан до " << keyCard.validity().end().label() << "\n";

        OccupancyReport report(hotel, Date(10));
        std::cout << "Загрузка: " << report.bookedRooms() << " из " << hotel.roomCount()
                  << " (" << report.occupancyPercent() << "%), выручка: "
                  << report.expectedRevenue().format() << "\n";

        // Отмена второй брони со штрафом
        const Reservation& second = hotel.book(2, 2, DateRange(Date(20), Date(22)));
        Money penalty = hotel.cancelReservation(second.id(), Date(18));
        std::cout << "Отмена брони " << second.id() << ", штраф: " << penalty.format() << "\n";

        // Ресторан и рум-сервис
        MenuItem borscht("Борщ", Money(1200), "суп");
        MenuItem tea("Чай", Money(300), "напиток");
        Menu menu("Основное меню");
        menu.addItem(borscht);
        menu.addItem(tea);
        Restaurant restaurant("Гостиный двор", menu);
        restaurant.addTable(Table(1, 2));
        restaurant.addTable(Table(2, 4));
        const int seatedTable = restaurant.seatParty(3);

        Person waiterPerson("Сергей", "Орлов", 24, ContactInfo("+375295556677", "waiter@hotel.by"));
        Employee waiterBase(waiterPerson, 3, "Официант", Money(150000), Date(0));
        Waiter waiter(waiterBase);
        waiter.assignTable(seatedTable);
        waiter.addTip(Money(500));

        RoomServiceOrder roomService(reservation.room());
        roomService.addItem(borscht);
        roomService.addItem(tea);
        roomService.assignWaiter(waiter);
        roomService.deliver();
        std::cout << "Столик " << seatedTable << ", рум-сервис: " << roomService.total().format() << "\n";

        // Развлечения и услуги
        Parking parking(Money(800));
        parking.addSpot(ParkingSpot(1));
        parking.addSpot(ParkingSpot(2));
        const int parkedSpot = parking.parkCar("AB1234-5");

        ConferenceHall hall("Большой зал", 30, Money(5000));
        ConferenceBooking conference(hall, guest1, DateRange(Date(10), Date(11)), 20);

        SpaTreatment massage("Массаж", 60, Money(5000));
        SpaBooking spa1(massage, guest1, 600);
        SpaBooking spa2(massage, guest2, 630);

        ShuttleTransfer shuttle(guest1, "Аэропорт", Money(3000));
        shuttle.confirm();

        std::cout << "Парковка: место " << parkedSpot << ", свободно " << parking.freeSpots() << "\n"
                  << "Конференция: " << conference.totalCost(4).format() << "\n"
                  << "Спа: " << spa1.cost().format() << " и " << spa2.cost().format()
                  << ", пересечение: " << (spa1.overlaps(spa2) ? "да" : "нет") << "\n";

        // Счёт, налог, платежи, депозит, возврат
        TaxRule vat("НДС", 20);
        Invoice invoice(1, guest1, vat);
        invoice.addItem(InvoiceItem("Проживание", reservation.totalCost(), 1));
        invoice.addItem(roomService.toInvoiceItem());
        invoice.addItem(shuttle.toInvoiceItem());
        invoice.addPayment(Payment(1, Money(20000), PaymentMethod::Card));
        Deposit deposit(reservation, Money(5000));
        deposit.applyToInvoice(invoice, 2);
        if (invoice.balanceDue().cents() > 0)
            invoice.addPayment(Payment(3, invoice.balanceDue(), PaymentMethod::Transfer));

        std::cout << "Счёт: подытог " << invoice.subtotal().format()
                  << ", налог " << invoice.taxAmount().format()
                  << ", итого " << invoice.total().format()
                  << ", оплачено: " << (invoice.isSettled() ? "да" : "нет") << "\n";

        Payment refundable(10, Money(3000), PaymentMethod::Cash);
        refundable.process();
        Refund refund(refundable, Money(1000), "Отмена услуги");
        std::cout << "Возврат: " << refund.amount().format()
                  << ", остаток платежа: " << refund.remainder().format() << "\n";

        // Выезд и уборка
        CheckOutRecord checkOut(reservation, Date(13));
        checkOut.addExtraCharge(Money(1500));
        Money finalAmount = checkOut.performCheckOut();
        reservation.guest().earnPointsForStay(reservation.stay().nights());

        Person hkPerson("Елена", "Соколова", 45, ContactInfo("+375296667788", "hk@hotel.by"));
        Employee hkBase(hkPerson, 4, "Горничная", Money(140000), Date(0));
        Housekeeper housekeeper(hkBase, 1);
        housekeeper.startShift();
        CleaningTask cleaning(reservation.room(), housekeeper);
        cleaning.complete();
        const std::string afterCleaning = reservation.room().statusName();
        reservation.room().sendToMaintenance();

        Person techPerson("Павел", "Морозов", 38, ContactInfo("+375297778899", "tech@hotel.by"));
        Employee techBase(techPerson, 5, "Техник", Money(170000), Date(0));
        Technician technician(techBase, "сантехника");
        MaintenanceRequest request(1, room102, "Протечка крана");
        request.assign(technician);
        request.resolve(Money(6000));

        std::cout << "Выезд: " << finalAmount.format()
                  << ", статус после уборки: " << afterCleaning
                  << ", после перевода в ремонт: " << reservation.room().statusName()
                  << ", ремонт: " << request.cost().format() << "\n";

        // Отзывы, уведомления, жалобы, забытые вещи
        Review review(guest1, 5, "Отличный сервис", Date(14));
        Notification notification(guest1, "Спасибо за отзыв, ждём вас снова!");
        notification.send();
        Complaint complaint(guest2, "Шум под окнами");
        complaint.escalateTo(manager);
        complaint.resolve(Money(2000));

        LostItem lost("Зонт", room101, Date(13));
        lost.claim();
        InventoryItem towels("Полотенца", 20, 5);
        towels.consume(4);

        std::cout << "Отзыв: " << review.summary() << "\n"
                  << "Уведомление: " << notification.preview() << "\n"
                  << "Жалоба решена: " << (!complaint.isOpen() ? "да" : "нет")
                  << ", компенсация " << complaint.compensation().format() << "\n"
                  << "Полотенца на складе: " << towels.quantity() << "\n";

        // Демонстрация обработки ошибки
        hotel.findRoom(999);
    } catch (const HotelException& e) {
        std::cout << "Ошибка: " << e.what() << "\n";
    }
    return 0;
}
