#include <cmath>
#include <exception>
#include <iostream>
#include <string>
#include <vector>

#include "billing.hpp"
#include "booking.hpp"
#include "common.hpp"
#include "dining.hpp"
#include "facilities.hpp"
#include "feedback.hpp"
#include "hotel.hpp"
#include "housekeeping.hpp"
#include "people.hpp"
#include "rooms.hpp"

namespace {

struct TestCase {
    const char* name;
    void (*run)();
};

std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

int g_failures = 0;

struct Registrar {
    Registrar(const char* name, void (*run)()) { registry().push_back({name, run}); }
};

void fail(const char* file, int line, const std::string& message) {
    ++g_failures;
    std::cerr << "FAIL " << file << ":" << line << ": " << message << '\n';
}

#define TEST_CASE(name)                                      \
    static void name();                                      \
    static Registrar reg_##name(#name, &name);               \
    static void name()

#define CHECK(condition)                                                         \
    do {                                                                         \
        if (!(condition)) fail(__FILE__, __LINE__, "CHECK(" #condition ")");     \
    } while (false)

#define CHECK_NEAR(actual, expected)                                             \
    do {                                                                         \
        if (std::fabs((actual) - (expected)) > 1e-9)                             \
            fail(__FILE__, __LINE__, "CHECK_NEAR(" #actual ", " #expected ")"); \
    } while (false)

#define CHECK_THROWS(expression, ExceptionType)                                  \
    do {                                                                         \
        bool caught = false;                                                     \
        try {                                                                    \
            expression;                                                          \
        } catch (const ExceptionType&) {                                         \
            caught = true;                                                       \
        } catch (...) {                                                          \
        }                                                                        \
        if (!caught)                                                             \
            fail(__FILE__, __LINE__, "expected " #ExceptionType " from " #expression); \
    } while (false)

const ContactInfo kContact("+79991234567", "ivan@example.com");

struct GuestFixture {
    ContactInfo contact{"+79991234567", "ivan@example.com"};
    Person person{"Ivan", "Petrov", 30, contact};
    LoyaltyCard card{"LC-1"};
    PassportData passport{"1234567890", "RU", Date(500)};
    Guest guest{person, 1, passport, card};
};

TEST_CASE(moneyArithmeticAndFormatting) {
    Money a(10000);
    Money b(2500);
    CHECK(a.cents() == 10000);
    CHECK(a.add(b).cents() == 12500);
    CHECK(a.subtract(b).cents() == 7500);
    CHECK(a.multiply(3).cents() == 30000);
    CHECK(a.percentOf(10).cents() == 1000);
    CHECK(Money(0).isZero());
    CHECK(!Money(1).isZero());
    CHECK(!Money(0).isNegative());
    CHECK(a.format() == "100.00");
    CHECK(Money(5).format() == "0.05");
    CHECK(Money(12345).format() == "123.45");
}

TEST_CASE(moneyValidation) {
    CHECK_THROWS(Money(-1), InvalidDataException);
    CHECK_THROWS(Money(100).subtract(Money(200)), InvalidDataException);
    CHECK_THROWS(Money(100).multiply(-1), InvalidDataException);
    CHECK_THROWS(Money(100).percentOf(-1), InvalidDataException);
    CHECK_THROWS(Money(100).percentOf(101), InvalidDataException);
    CHECK(Money(100).subtract(Money(100)).isZero());
}

TEST_CASE(dateAndDateRange) {
    Date start(10);
    Date end(15);
    CHECK(start.dayNumber() == 10);
    CHECK(start.plusDays(5) == end);
    CHECK(start.daysTo(end) == 5);
    CHECK(start.isBefore(end));
    CHECK(end.isAfter(start));
    CHECK(!start.isAfter(start));
    CHECK_THROWS(Date(-1), InvalidDataException);

    DateRange range(start, end);
    CHECK(range.nights() == 5);
    CHECK(range.contains(Date(10)));
    CHECK(range.contains(Date(14)));
    CHECK(!range.contains(Date(15)));
    CHECK(range.overlaps(DateRange(Date(14), Date(20))));
    CHECK(!range.overlaps(DateRange(Date(15), Date(20))));
    CHECK(!range.overlaps(DateRange(Date(0), Date(10))));
    CHECK_THROWS(DateRange(end, start), InvalidDateRangeException);
    CHECK_THROWS(DateRange(start, start), InvalidDateRangeException);
}

TEST_CASE(addressAndContactInfo) {
    Address address("Lenina 1", "Moscow", "Russia", "123456");
    CHECK(address.city() == "Moscow");
    CHECK(address.formatted() == "Lenina 1, 123456 Moscow, Russia");
    Address sameCity("Tverskaya 2", "Moscow", "Russia", "654321");
    Address otherCity("Lenina 1", "Kazan", "Russia", "123456");
    CHECK(address.sameCity(sameCity));
    CHECK(!address.sameCity(otherCity));
    CHECK_THROWS(Address("", "Moscow", "Russia", "123456"), InvalidDataException);

    ContactInfo contact("+79991234567", "ivan@example.com");
    CHECK(contact.phone() == "+79991234567");
    CHECK(contact.email() == "ivan@example.com");
    CHECK(contact.emailDomain() == "example.com");
    CHECK(contact.maskedPhone() == "*********567");
    CHECK(contact.sameEmailDomain(ContactInfo("+70000000000", "petr@example.com")));
    CHECK(!contact.sameEmailDomain(ContactInfo("+70000000000", "petr@other.org")));
    CHECK_THROWS(ContactInfo("123", "ivan@example.com"), InvalidDataException);
    CHECK_THROWS(ContactInfo("+79991234567", "invalid-email"), InvalidDataException);
    CHECK_THROWS(ContactInfo("+79991234567", "@example.com"), InvalidDataException);
    CHECK_THROWS(ContactInfo("+79991234567", "ivan@"), InvalidDataException);
}

TEST_CASE(amenityAndBed) {
    Amenity breakfast("Breakfast", Money(500));
    CHECK(breakfast.name() == "Breakfast");
    CHECK(breakfast.dailyCharge().cents() == 500);
    CHECK(!breakfast.isComplimentary());
    CHECK(breakfast.chargeForNights(3).cents() == 1500);
    CHECK(breakfast.describe().find("Breakfast") != std::string::npos);
    CHECK_THROWS(breakfast.chargeForNights(0), InvalidDataException);
    CHECK_THROWS(Amenity("", Money(0)), InvalidDataException);

    Amenity wifi("WiFi", Money(0));
    CHECK(wifi.isComplimentary());

    Bed single(BedKind::Single, 1);
    CHECK(single.kind() == BedKind::Single);
    CHECK(single.capacity() == 1);
    CHECK(single.kindName() == "Single");
    CHECK(single.fitsGuests(1));
    CHECK(!single.fitsGuests(0));
    CHECK(!single.fitsGuests(2));
    CHECK(Bed(BedKind::Double, 2).kindName() == "Double");
    CHECK(Bed(BedKind::King, 2).kindName() == "King");
    CHECK_THROWS(Bed(BedKind::Single, 0), InvalidDataException);
}

TEST_CASE(roomTypePricing) {
    RoomType standard("Standard", 2, Money(10000));
    CHECK(standard.name() == "Standard");
    CHECK(standard.capacity() == 2);
    CHECK(standard.baseRate().cents() == 10000);
    standard.addBed(Bed(BedKind::Single, 1));
    standard.addBed(Bed(BedKind::Single, 1));
    standard.addAmenity(Amenity("WiFi", Money(500)));
    standard.addAmenity(Amenity("Breakfast", Money(0)));
    CHECK(standard.totalBedCapacity() == 2);
    CHECK(standard.amenitiesDailyCost().cents() == 500);
    CHECK(standard.hasAmenity("WiFi"));
    CHECK(!standard.hasAmenity("Spa"));
    CHECK(standard.canHost(2));
    CHECK(!standard.canHost(0));
    CHECK(!standard.canHost(3));
    CHECK(standard.nightlyRate().cents() == 10500);
    CHECK_THROWS(RoomType("", 2, Money(100)), InvalidDataException);
    CHECK_THROWS(RoomType("Bad", 0, Money(100)), InvalidDataException);
}

TEST_CASE(roomStatusTransitions) {
    RoomType type("Standard", 2, Money(10000));
    Room room(101, 1, type);
    CHECK(room.number() == 101);
    CHECK(room.floor() == 1);
    CHECK(room.isAvailable());
    CHECK(room.status() == RoomStatus::Available);
    CHECK(room.ratePerNight().cents() == 10000);

    room.occupy();
    CHECK(room.status() == RoomStatus::Occupied);
    CHECK(!room.isAvailable());
    CHECK_THROWS(room.occupy(), RoomNotAvailableException);
    CHECK_THROWS(room.markAvailable(), InvalidStatusTransitionException);
    CHECK_THROWS(room.sendToMaintenance(), InvalidStatusTransitionException);

    room.release();
    CHECK(room.status() == RoomStatus::Cleaning);
    CHECK_THROWS(room.release(), InvalidStatusTransitionException);
    room.markAvailable();
    CHECK(room.isAvailable());

    room.sendToMaintenance();
    CHECK(room.status() == RoomStatus::Maintenance);
    CHECK_THROWS(room.occupy(), RoomNotAvailableException);
    room.markAvailable();
    CHECK(room.isAvailable());
    CHECK_THROWS(Room(0, 1, type), InvalidDataException);
    CHECK_THROWS(Room(101, 0, type), InvalidDataException);
}

TEST_CASE(floorRoomLookup) {
    RoomType type("Standard", 2, Money(10000));
    Room room201(201, 2, type);
    Room room301(301, 3, type);
    Floor floor(2);
    CHECK(floor.number() == 2);
    CHECK_THROWS(floor.addRoom(room301), InvalidDataException);
    floor.addRoom(room201);
    CHECK_THROWS(floor.addRoom(room201), InvalidDataException);
    CHECK(floor.rooms().size() == 1);
    Room* found = floor.findRoom(201);
    CHECK(found == &room201);
    CHECK_THROWS(floor.findRoom(999), RoomNotFoundException);
    CHECK(floor.availableRooms().size() == 1);
    CHECK(floor.occupiedCount() == 0);
    room201.occupy();
    CHECK(floor.availableRooms().empty());
    CHECK(floor.occupiedCount() == 1);
    CHECK_THROWS(Floor(0), InvalidDataException);
}

TEST_CASE(keyCardValidity) {
    RoomType type("Standard", 2, Money(10000));
    Room room(101, 1, type);
    Room other(102, 1, type);
    DateRange stay(Date(10), Date(20));
    KeyCard card("K-1", room, stay);
    CHECK(card.cardId() == "K-1");
    CHECK(card.isActive());
    CHECK(card.validity().nights() == 10);
    CHECK(card.isValidOn(Date(10)));
    CHECK(card.isValidOn(Date(19)));
    CHECK(!card.isValidOn(Date(20)));
    CHECK(!card.isValidOn(Date(9)));
    CHECK(card.opens(room, Date(15)));
    CHECK(!card.opens(other, Date(15)));

    card.extend(Date(25));
    CHECK(card.isValidOn(Date(24)));
    card.deactivate();
    CHECK(!card.isActive());
    CHECK(!card.isValidOn(Date(24)));
    CHECK_THROWS(card.extend(Date(30)), InvalidStatusTransitionException);
    CHECK_THROWS(KeyCard("", room, stay), InvalidDataException);
}

TEST_CASE(personAndGuest) {
    Person person("Ivan", "Petrov", 30, kContact);
    CHECK(person.firstName() == "Ivan");
    CHECK(person.lastName() == "Petrov");
    CHECK(person.fullName() == "Ivan Petrov");
    CHECK(person.age() == 30);
    CHECK(person.isAdult());
    CHECK(person.initials() == "IP");
    CHECK(person.contact().email() == "ivan@example.com");
    CHECK(!Person("Kid", "Petrov", 17, kContact).isAdult());
    CHECK_THROWS(Person("", "Petrov", 30, kContact), InvalidDataException);
    CHECK_THROWS(Person("Ivan", "Petrov", -1, kContact), InvalidDataException);
    CHECK_THROWS(Person("Ivan", "Petrov", 121, kContact), InvalidDataException);

    GuestFixture fx;
    Guest& guest = fx.guest;
    CHECK(guest.guestId() == 1);
    CHECK(guest.passport().number() == "1234567890");
    CHECK(guest.loyaltyCard().cardNumber() == "LC-1");
    CHECK(guest.fullName() == "Ivan Petrov");
    CHECK(guest.describe() == "Гость: Ivan Petrov #1");
    guest.addPreference("quiet");
    CHECK(guest.hasPreference("quiet"));
    guest.addPreference("quiet");
    CHECK(guest.preferences().size() == 1);
    CHECK_THROWS(guest.addPreference(""), InvalidDataException);
    Person other("Petr", "Sidorov", 40, kContact);
    CHECK_THROWS(Guest(other, 0, fx.passport, fx.card), InvalidDataException);
}

TEST_CASE(passportExpiryAndMasking) {
    PassportData passport("1234567890", "RU", Date(500));
    CHECK(passport.number() == "1234567890");
    CHECK(passport.country() == "RU");
    CHECK(passport.expiry() == Date(500));
    CHECK(!passport.isExpiredOn(Date(500)));
    CHECK(passport.isExpiredOn(Date(501)));
    passport.ensureValidOn(Date(500));
    CHECK_THROWS(passport.ensureValidOn(Date(501)), ExpiredDocumentException);
    CHECK(passport.maskedNumber() == "******7890");
    CHECK(PassportData("1234", "RU", Date(500)).maskedNumber() == "****");
    CHECK_THROWS(PassportData("", "RU", Date(500)), InvalidDataException);
    CHECK_THROWS(PassportData("1234", "", Date(500)), InvalidDataException);
}

TEST_CASE(loyaltyCardTiers) {
    LoyaltyCard card("LC-9");
    CHECK(card.cardNumber() == "LC-9");
    CHECK(card.tier() == LoyaltyTier::Standard);
    CHECK(card.tierName() == "Standard");
    CHECK(card.discountPercent() == 0);

    card.earnPoints(499);
    CHECK(card.points() == 499);
    CHECK(card.tier() == LoyaltyTier::Standard);
    card.earnPoints(1);
    CHECK(card.points() == 500);
    CHECK(card.tier() == LoyaltyTier::Silver);
    CHECK(card.tierName() == "Silver");
    CHECK(card.discountPercent() == 5);

    card.earnPoints(1500);
    CHECK(card.tier() == LoyaltyTier::Gold);
    CHECK(card.tierName() == "Gold");
    CHECK(card.discountPercent() == 10);

    card.redeemPoints(1501);
    CHECK(card.points() == 499);
    CHECK(card.tier() == LoyaltyTier::Standard);
    CHECK(card.discountPercent() == 0);
    CHECK_THROWS(card.redeemPoints(500), InvalidDataException);
    CHECK_THROWS(card.redeemPoints(0), InvalidDataException);
    CHECK_THROWS(card.earnPoints(0), InvalidDataException);
    CHECK_THROWS(LoyaltyCard(""), InvalidDataException);
}

TEST_CASE(guestLoyaltyBenefits) {
    GuestFixture fx;
    Guest& guest = fx.guest;
    CHECK(!guest.isVip());
    CHECK(guest.discountPercent() == 0);

    guest.earnPointsForStay(20);
    CHECK(fx.card.points() == 1000);
    CHECK(fx.card.tier() == LoyaltyTier::Silver);
    CHECK(guest.discountPercent() == 5);
    CHECK(!guest.isVip());

    guest.earnPointsForStay(20);
    CHECK(fx.card.points() == 2000);
    CHECK(guest.isVip());
    CHECK(guest.discountPercent() == 10);
    CHECK_THROWS(guest.earnPointsForStay(0), InvalidDataException);
}

TEST_CASE(employeeCompensationAndShifts) {
    Person person("Anna", "Sidorova", 29, kContact);
    Employee employee(person, 10, "porter", Money(50000), Date(0));
    CHECK(employee.employeeId() == 10);
    CHECK(employee.position() == "porter");
    CHECK(employee.salary().cents() == 50000);
    CHECK(employee.calculatePay().cents() == 50000);
    CHECK(!employee.isOnDuty());
    CHECK(employee.daysEmployed(Date(10)) == 10);
    CHECK(employee.daysEmployed(Date(0)) == 0);

    employee.raiseSalary(10);
    CHECK(employee.salary().cents() == 55000);
    CHECK_THROWS(employee.raiseSalary(0), InvalidDataException);
    CHECK_THROWS(employee.raiseSalary(101), InvalidDataException);

    employee.startShift();
    CHECK(employee.isOnDuty());
    CHECK_THROWS(employee.startShift(), InvalidStatusTransitionException);
    employee.endShift();
    CHECK(!employee.isOnDuty());
    CHECK_THROWS(employee.endShift(), InvalidStatusTransitionException);

    CHECK_THROWS(Employee(person, 0, "porter", Money(1), Date(0)), InvalidDataException);
    CHECK_THROWS(Employee(person, 1, "", Money(1), Date(0)), InvalidDataException);
}

TEST_CASE(receptionistAndManager) {
    Person person("Anna", "Sidorova", 29, kContact);
    Employee base(person, 10, "receptionist", Money(50000), Date(0));
    Receptionist receptionist(base, 3);
    CHECK(receptionist.deskNumber() == 3);
    CHECK(receptionist.speaksLanguage("русский"));
    CHECK(!receptionist.speaksLanguage("english"));
    receptionist.addLanguage("english");
    CHECK(receptionist.speaksLanguage("english"));
    receptionist.addLanguage("english");
    receptionist.assignDesk(5);
    CHECK(receptionist.deskNumber() == 5);
    CHECK_THROWS(receptionist.assignDesk(0), InvalidDataException);
    CHECK_THROWS(receptionist.addLanguage(""), InvalidDataException);
    CHECK_THROWS(Receptionist(base, 0), InvalidDataException);

    Person second("Petr", "Petrov", 35, kContact);
    Employee subordinate(second, 11, "porter", Money(40000), Date(0));
    Manager manager(base, "front office", Money(10000));
    CHECK(manager.department() == "front office");
    CHECK(manager.bonusBudget().cents() == 10000);
    CHECK(manager.teamSize() == 0);
    CHECK(!manager.manages(subordinate));
    manager.addSubordinate(subordinate);
    CHECK(manager.teamSize() == 1);
    CHECK(manager.manages(subordinate));
    CHECK_THROWS(manager.addSubordinate(subordinate), InvalidDataException);
    CHECK(manager.awardBonus(subordinate, Money(3000)).cents() == 3000);
    CHECK(manager.bonusBudget().cents() == 7000);
    CHECK_THROWS(manager.awardBonus(subordinate, Money(8000)), InsufficientFundsException);
    CHECK_THROWS(manager.awardBonus(receptionist, Money(100)), InvalidDataException);
    CHECK_THROWS(Manager(base, "", Money(100)), InvalidDataException);
}

TEST_CASE(cancellationPolicy) {
    CancellationPolicy policy(2, 50);
    CHECK(policy.freeCancelDays() == 2);
    CHECK(policy.penaltyPercent() == 50);
    Date arrival(10);
    CHECK(policy.isFreeCancel(arrival, Date(8)));
    CHECK(!policy.isFreeCancel(arrival, Date(9)));
    CHECK(policy.penaltyFor(Money(10000), arrival, Date(8)).cents() == 0);
    CHECK(policy.penaltyFor(Money(10000), arrival, Date(9)).cents() == 5000);
    CHECK(policy.penaltyFor(Money(10000), arrival, Date(10)).cents() == 5000);
    CHECK_THROWS(CancellationPolicy(-1, 50), InvalidDataException);
    CHECK_THROWS(CancellationPolicy(2, -1), InvalidDataException);
    CHECK_THROWS(CancellationPolicy(2, 101), InvalidDataException);
}

TEST_CASE(promoCodeAndSeasonalRate) {
    DateRange validity(Date(10), Date(20));
    PromoCode promo("SUMMER", 20, validity, 2);
    CHECK(promo.code() == "SUMMER");
    CHECK(promo.usesLeft() == 2);
    CHECK(promo.isValidOn(Date(10)));
    CHECK(promo.isValidOn(Date(19)));
    CHECK(!promo.isValidOn(Date(20)));
    CHECK(promo.discountFor(Money(10000)).cents() == 2000);
    CHECK(promo.redeem(Date(15), Money(10000)).cents() == 2000);
    CHECK(promo.usesLeft() == 1);
    CHECK(promo.redeem(Date(15), Money(10000)).cents() == 2000);
    CHECK(promo.usesLeft() == 0);
    CHECK(!promo.isValidOn(Date(15)));
    CHECK_THROWS(promo.redeem(Date(15), Money(10000)), InvalidPromoCodeException);
    CHECK_THROWS(PromoCode("", 20, validity, 1), InvalidDataException);
    CHECK_THROWS(PromoCode("X", 0, validity, 1), InvalidDataException);
    CHECK_THROWS(PromoCode("X", 101, validity, 1), InvalidDataException);
    CHECK_THROWS(PromoCode("X", 10, validity, -1), InvalidDataException);

    SeasonalRate season("High", validity, 25);
    CHECK(season.name() == "High");
    CHECK(season.appliesOn(Date(10)));
    CHECK(!season.appliesOn(Date(20)));
    CHECK(season.adjust(Money(8000)).cents() == 2000);
    CHECK(season.applyIfActive(Money(8000), Date(15)).cents() == 10000);
    CHECK(season.applyIfActive(Money(8000), Date(25)).cents() == 8000);
    CHECK_THROWS(SeasonalRate("", validity, 10), InvalidDataException);
    CHECK_THROWS(SeasonalRate("Low", validity, 0), InvalidDataException);
    CHECK_THROWS(SeasonalRate("Low", validity, 101), InvalidDataException);
}

TEST_CASE(reservationLifecycle) {
    RoomType type("Standard", 2, Money(10000));
    Room room(101, 1, type);
    GuestFixture fx;
    DateRange stay(Date(10), Date(13));
    Reservation reservation(1, fx.guest, room, stay, 2);
    CHECK(reservation.id() == 1);
    CHECK(&reservation.guest() == &fx.guest);
    CHECK(&reservation.room() == &room);
    CHECK(reservation.stay().nights() == 3);
    CHECK(reservation.totalCost().cents() == 30000);
    CHECK(reservation.status() == ReservationStatus::Pending);
    CHECK(reservation.isActive());
    CHECK(reservation.overlapsWith(DateRange(Date(12), Date(15))));
    CHECK(!reservation.overlapsWith(DateRange(Date(13), Date(15))));

    CHECK_THROWS(reservation.checkIn(), InvalidStatusTransitionException);
    CHECK_THROWS(reservation.checkOut(), InvalidStatusTransitionException);
    reservation.confirm();
    reservation.checkIn();
    CHECK(reservation.status() == ReservationStatus::CheckedIn);
    reservation.checkOut();
    CHECK(reservation.status() == ReservationStatus::CheckedOut);
    CHECK(!reservation.isActive());
    CHECK_THROWS(reservation.checkOut(), InvalidStatusTransitionException);

    Reservation confirmed(2, fx.guest, room, stay, 2);
    confirmed.confirm();
    CHECK(confirmed.status() == ReservationStatus::Confirmed);
    CHECK_THROWS(confirmed.confirm(), InvalidStatusTransitionException);
    confirmed.checkIn();
    CHECK_THROWS(confirmed.cancel(Date(10), CancellationPolicy(2, 50)), CancellationNotAllowedException);

    Reservation cancellable(3, fx.guest, room, stay, 2);
    CancellationPolicy policy(2, 50);
    CHECK(cancellable.cancel(Date(8), policy).cents() == 0);
    CHECK(cancellable.status() == ReservationStatus::Cancelled);
    CHECK(!cancellable.isActive());
    CHECK_THROWS(cancellable.cancel(Date(8), policy), CancellationNotAllowedException);

    Reservation lateCancel(4, fx.guest, room, stay, 2);
    CHECK(lateCancel.cancel(Date(10), policy).cents() == 15000);
}

TEST_CASE(reservationCapacity) {
    RoomType type("Standard", 2, Money(10000));
    Room room(101, 1, type);
    GuestFixture fx;
    DateRange stay(Date(10), Date(13));
    CHECK_THROWS(Reservation(1, fx.guest, room, stay, 3), CapacityExceededException);
    CHECK_THROWS(Reservation(0, fx.guest, room, stay, 2), InvalidDataException);
    CHECK_THROWS(Reservation(1, fx.guest, room, stay, 0), InvalidDataException);
    Reservation ok(1, fx.guest, room, stay, 2);
    CHECK(ok.statusName() == "ожидает подтверждения");
    ok.confirm();
    CHECK(ok.statusName() == "подтверждена");
    ok.checkIn();
    CHECK(ok.statusName() == "заселён");
    ok.checkOut();
    CHECK(ok.statusName() == "выехал");
    Reservation cancelled(2, fx.guest, room, stay, 1);
    cancelled.cancel(Date(8), CancellationPolicy(2, 50));
    CHECK(cancelled.statusName() == "отменена");
}

TEST_CASE(checkInOutFlow) {
    RoomType type("Standard", 2, Money(10000));
    Room room(101, 1, type);
    GuestFixture fx;
    DateRange stay(Date(10), Date(13));
    Reservation reservation(1, fx.guest, room, stay, 2);
    reservation.confirm();
    Person staff("Anna", "Sidorova", 29, kContact);
    Employee employee(staff, 10, "receptionist", Money(50000), Date(0));
    Receptionist receptionist(employee, 1);
    CheckInRecord checkIn(reservation, receptionist, Date(10));
    CHECK_THROWS(checkIn.performCheckIn("K-1"), EmployeeNotAvailableException);

    receptionist.startShift();
    KeyCard key = checkIn.performCheckIn("K-1");
    CHECK(key.cardId() == "K-1");
    CHECK(key.opens(room, Date(11)));
    CHECK(reservation.status() == ReservationStatus::CheckedIn);
    CHECK(room.status() == RoomStatus::Occupied);

    CheckOutRecord checkOut(reservation, Date(14));
    CHECK(checkOut.wasLate());
    checkOut.addExtraCharge(Money(2000));
    CHECK(checkOut.extraCharges().cents() == 2000);
    CHECK(checkOut.finalAmount().cents() == 32000);
    CHECK(checkOut.performCheckOut().cents() == 32000);
    CHECK(reservation.status() == ReservationStatus::CheckedOut);
    CHECK(room.status() == RoomStatus::Cleaning);

    Room secondRoom(102, 1, type);
    LoyaltyCard secondCard("LC-2");
    PassportData expired("9999999999", "RU", Date(5));
    Guest secondGuest(fx.person, 2, expired, secondCard);
    Reservation secondReservation(2, secondGuest, secondRoom, stay, 1);
    secondReservation.confirm();
    CheckInRecord expiredCheckIn(secondReservation, receptionist, Date(10));
    CHECK_THROWS(expiredCheckIn.performCheckIn("K-2"), ExpiredDocumentException);
    CHECK(secondReservation.status() == ReservationStatus::Confirmed);
    CHECK(secondRoom.isAvailable());
}

TEST_CASE(invoiceTotalsAndPayments) {
    GuestFixture fx;
    TaxRule vat("VAT", 20);
    CHECK(vat.name() == "VAT");
    CHECK(vat.ratePercent() == 20);
    CHECK(vat.taxFor(Money(10000)).cents() == 2000);
    CHECK(vat.withTax(Money(10000)).cents() == 12000);
    CHECK_THROWS(TaxRule("", 20), InvalidDataException);
    CHECK_THROWS(TaxRule("VAT", 101), InvalidDataException);

    InvoiceItem roomItem("Room", Money(10000), 2);
    CHECK(roomItem.description() == "Room");
    CHECK(roomItem.quantity() == 2);
    CHECK(roomItem.total().cents() == 20000);
    roomItem.increaseQuantity(1);
    CHECK(roomItem.total().cents() == 30000);
    CHECK_THROWS(roomItem.increaseQuantity(0), InvalidDataException);
    CHECK_THROWS(InvoiceItem("", Money(100), 1), InvalidDataException);
    CHECK_THROWS(InvoiceItem("Item", Money(100), 0), InvalidDataException);

    Invoice invoice(1, fx.guest, vat);
    CHECK(invoice.invoiceId() == 1);
    CHECK(&invoice.guest() == &fx.guest);
    invoice.addItem(roomItem);
    invoice.addItem(InvoiceItem("Minibar", Money(500), 3));
    CHECK(invoice.subtotal().cents() == 31500);
    CHECK(invoice.taxAmount().cents() == 6300);
    CHECK(invoice.total().cents() == 37800);
    CHECK(invoice.payments().empty());
    CHECK(invoice.paidAmount().cents() == 0);
    CHECK(invoice.balanceDue().cents() == 37800);
    CHECK(!invoice.isSettled());

    Payment first(1, Money(10000), PaymentMethod::Card);
    CHECK(first.paymentId() == 1);
    CHECK(first.amount().cents() == 10000);
    CHECK(first.methodName() == "карта");
    CHECK(!first.isPaid());
    invoice.addPayment(first);
    CHECK(invoice.payments().size() == 1);
    CHECK(invoice.payments()[0].isPaid());
    CHECK(invoice.paidAmount().cents() == 10000);
    CHECK(invoice.balanceDue().cents() == 27800);
    CHECK(!invoice.isSettled());

    Payment overpay(2, Money(27801), PaymentMethod::Transfer);
    CHECK(overpay.methodName() == "перевод");
    CHECK_THROWS(invoice.addPayment(overpay), InvalidPaymentException);
    Payment rest(2, Money(27800), PaymentMethod::Cash);
    CHECK(rest.methodName() == "наличные");
    invoice.addPayment(rest);
    CHECK(invoice.balanceDue().isZero());
    CHECK(invoice.isSettled());
    CHECK_THROWS(Invoice(0, fx.guest, vat), InvalidDataException);
    CHECK_THROWS(Payment(0, Money(100), PaymentMethod::Cash), InvalidPaymentException);
    CHECK_THROWS(Payment(1, Money(0), PaymentMethod::Cash), InvalidPaymentException);
    CHECK(!first.isPaid());
    first.process();
    CHECK(first.isPaid());
    CHECK_THROWS(first.process(), InvalidPaymentException);
}

TEST_CASE(paymentDepositRefund) {
    Payment payment(1, Money(5000), PaymentMethod::Cash);
    CHECK(!payment.isPaid());
    payment.process();
    CHECK(payment.isPaid());
    CHECK_THROWS(payment.process(), InvalidPaymentException);

    Refund full(payment, Money(5000), "cancelled");
    CHECK(full.amount().cents() == 5000);
    CHECK(full.isFull());
    CHECK(full.remainder().cents() == 0);
    Refund partial(payment, Money(2000), "partial");
    CHECK(!partial.isFull());
    CHECK(partial.remainder().cents() == 3000);
    CHECK_THROWS(Refund(payment, Money(5001), "too much"), InvalidPaymentException);
    CHECK_THROWS(Refund(payment, Money(100), ""), InvalidDataException);
    Payment unpaid(2, Money(1000), PaymentMethod::Card);
    CHECK_THROWS(Refund(unpaid, Money(100), "unpaid"), InvalidPaymentException);

    RoomType type("Standard", 2, Money(10000));
    Room room(101, 1, type);
    GuestFixture fx;
    Reservation reservation(1, fx.guest, room, DateRange(Date(10), Date(12)), 2);
    Invoice invoice(1, fx.guest, TaxRule("VAT", 10));
    invoice.addItem(InvoiceItem("Room", Money(10000), 1));
    CHECK(invoice.total().cents() == 11000);

    Deposit deposit(reservation, Money(5000));
    CHECK(deposit.amount().cents() == 5000);
    CHECK(deposit.isHeld());
    deposit.applyToInvoice(invoice, 1);
    CHECK(invoice.paidAmount().cents() == 5000);
    CHECK(invoice.balanceDue().cents() == 6000);
    CHECK(!deposit.isHeld());
    CHECK_THROWS(deposit.applyToInvoice(invoice, 2), InvalidPaymentException);

    Deposit refundable(reservation, Money(3000));
    CHECK(refundable.release().cents() == 3000);
    CHECK(!refundable.isHeld());
    CHECK_THROWS(refundable.release(), InvalidPaymentException);
}

TEST_CASE(menuAndRestaurant) {
    TaxRule vat("VAT", 10);
    MenuItem pasta("Pasta", Money(1200), "Main");
    CHECK(pasta.name() == "Pasta");
    CHECK(pasta.price().cents() == 1200);
    CHECK(pasta.category() == "Main");
    CHECK(pasta.isAvailable());
    CHECK(pasta.priceWithTax(vat).cents() == 1320);
    pasta.markUnavailable();
    CHECK(!pasta.isAvailable());
    pasta.markAvailable();
    CHECK(pasta.isAvailable());
    CHECK_THROWS(MenuItem("", Money(100), "Main"), InvalidDataException);
    CHECK_THROWS(MenuItem("Soup", Money(100), ""), InvalidDataException);

    Menu menu("Dinner");
    CHECK(menu.title() == "Dinner");
    menu.addItem(pasta);
    CHECK_THROWS(menu.addItem(pasta), InvalidDataException);
    MenuItem& foundDish = menu.findItem("Pasta");
    CHECK(&foundDish == &pasta);
    CHECK_THROWS(menu.findItem("Steak"), InvalidDataException);
    CHECK(menu.availableItems().size() == 1);
    CHECK(menu.averagePrice().cents() == 1200);
    MenuItem soup("Soup", Money(800), "Starter");
    menu.addItem(soup);
    CHECK(menu.averagePrice().cents() == 1000);
    pasta.markUnavailable();
    CHECK(menu.availableItems().size() == 1);
    CHECK(menu.averagePrice().cents() == 800);
    pasta.markAvailable();
    CHECK_THROWS(Menu(""), InvalidDataException);

    Table small(1, 2);
    Table big(2, 4);
    CHECK(small.number() == 1);
    CHECK(small.seats() == 2);
    CHECK(small.fits(2));
    CHECK(!small.fits(3));
    CHECK(!small.fits(0));
    CHECK_THROWS(small.reserve(3), CapacityExceededException);
    small.reserve(2);
    CHECK(small.isReserved());
    CHECK_THROWS(small.reserve(2), InvalidStatusTransitionException);
    small.release();
    CHECK(!small.isReserved());
    CHECK_THROWS(small.release(), InvalidStatusTransitionException);
    CHECK_THROWS(Table(0, 2), InvalidDataException);
    CHECK_THROWS(Table(1, 0), InvalidDataException);

    Restaurant restaurant("Bistro", menu);
    CHECK(restaurant.name() == "Bistro");
    CHECK(&restaurant.menu() == &menu);
    restaurant.addTable(small);
    restaurant.addTable(big);
    CHECK(restaurant.freeTableCount() == 2);
    CHECK(restaurant.largestTable() == 4);
    CHECK(restaurant.seatParty(3) == 2);
    CHECK(restaurant.freeTableCount() == 1);
    CHECK_THROWS(restaurant.seatParty(4), CapacityExceededException);
    CHECK_THROWS(restaurant.seatParty(5), CapacityExceededException);
    restaurant.releaseTable(2);
    CHECK(restaurant.freeTableCount() == 2);
    CHECK_THROWS(restaurant.releaseTable(99), InvalidDataException);
    CHECK(restaurant.seatParty(2) == 1);
    restaurant.releaseTable(1);
    CHECK_THROWS(restaurant.releaseTable(1), InvalidStatusTransitionException);
    CHECK_THROWS(Restaurant("", menu), InvalidDataException);
}

TEST_CASE(waiterAndRoomService) {
    Person person("Petr", "Petrov", 28, kContact);
    Employee base(person, 20, "waiter", Money(30000), Date(0));
    Waiter waiter(base);
    CHECK(waiter.tips().isZero());
    CHECK(waiter.calculatePay().cents() == 30000);
    waiter.addTip(Money(1500));
    CHECK(waiter.tips().cents() == 1500);
    CHECK(waiter.calculatePay().cents() == 31500);
    waiter.assignTable(5);
    CHECK(waiter.servesTable(5));
    CHECK(!waiter.servesTable(6));
    CHECK_THROWS(waiter.assignTable(5), InvalidDataException);
    CHECK_THROWS(waiter.assignTable(0), InvalidDataException);

    RoomType type("Standard", 2, Money(10000));
    Room room(101, 1, type);
    MenuItem pasta("Pasta", Money(1200), "Main");
    RoomServiceOrder order(room);
    CHECK(!order.isDelivered());
    order.addItem(pasta);
    CHECK(order.total().cents() == 1200);
    CHECK_THROWS(order.deliver(), InvalidDataException);
    order.assignWaiter(waiter);
    order.deliver();
    CHECK(order.isDelivered());
    CHECK_THROWS(order.deliver(), InvalidStatusTransitionException);
    InvoiceItem invoiceItem = order.toInvoiceItem();
    CHECK(invoiceItem.quantity() == 1);
    CHECK(invoiceItem.total().cents() == 1200);
    CHECK(invoiceItem.description().find("101") != std::string::npos);

    MenuItem unavailable("Steak", Money(2500), "Main");
    unavailable.markUnavailable();
    RoomServiceOrder emptyOrder(room);
    CHECK_THROWS(emptyOrder.addItem(unavailable), InvalidDataException);
    CHECK_THROWS(emptyOrder.deliver(), InvalidDataException);
    CHECK_THROWS(emptyOrder.toInvoiceItem(), InvalidDataException);
}

TEST_CASE(parking) {
    ParkingSpot spot(1);
    CHECK(spot.number() == 1);
    CHECK(spot.isFree());
    CHECK(spot.plate().empty());
    CHECK_THROWS(spot.park(""), InvalidDataException);
    spot.park("A123BC");
    CHECK(!spot.isFree());
    CHECK(spot.plate() == "A123BC");
    CHECK_THROWS(spot.park("X000XX"), InvalidStatusTransitionException);
    spot.leave();
    CHECK(spot.isFree());
    CHECK(spot.plate().empty());
    CHECK_THROWS(spot.leave(), InvalidStatusTransitionException);
    CHECK_THROWS(ParkingSpot(0), InvalidDataException);

    Parking parking(Money(500));
    parking.addSpot(ParkingSpot(1));
    parking.addSpot(ParkingSpot(2));
    CHECK(parking.freeSpots() == 2);
    CHECK(parking.parkCar("A1") == 1);
    CHECK(parking.freeSpots() == 1);
    CHECK(parking.parkCar("B2") == 2);
    CHECK(parking.freeSpots() == 0);
    CHECK_THROWS(parking.parkCar("C3"), InvalidDataException);
    CHECK(parking.feeForDays(3).cents() == 1500);
    CHECK_THROWS(parking.feeForDays(0), InvalidDataException);
    CHECK(parking.releaseSpot(1, 2).cents() == 1000);
    CHECK(parking.freeSpots() == 1);
    CHECK_THROWS(parking.releaseSpot(1, 2), InvalidStatusTransitionException);
    CHECK_THROWS(parking.releaseSpot(99, 1), InvalidDataException);
}

TEST_CASE(conferenceAndSpa) {
    ConferenceHall hall("Main", 10, Money(2000));
    CHECK(hall.name() == "Main");
    CHECK(hall.capacity() == 10);
    CHECK(hall.fits(10));
    CHECK(!hall.fits(11));
    CHECK(!hall.fits(0));
    CHECK(hall.costForHours(3).cents() == 6000);
    CHECK_THROWS(hall.costForHours(0), InvalidDataException);
    CHECK_THROWS(ConferenceHall("", 10, Money(100)), InvalidDataException);
    CHECK_THROWS(ConferenceHall("Hall", 0, Money(100)), InvalidDataException);

    GuestFixture fx;
    DateRange period(Date(10), Date(12));
    ConferenceBooking booking(hall, fx.guest, period, 8);
    CHECK(booking.totalCost(3).cents() == 12000);
    ConferenceBooking overlapping(hall, fx.guest, DateRange(Date(11), Date(13)), 5);
    ConferenceBooking adjacent(hall, fx.guest, DateRange(Date(12), Date(14)), 5);
    CHECK(booking.conflictsWith(overlapping));
    CHECK(overlapping.conflictsWith(booking));
    CHECK(!booking.conflictsWith(adjacent));
    ConferenceHall otherHall("Second", 10, Money(2000));
    ConferenceBooking otherBooking(otherHall, fx.guest, DateRange(Date(10), Date(12)), 5);
    CHECK(!booking.conflictsWith(otherBooking));
    CHECK_THROWS(ConferenceBooking(hall, fx.guest, period, 11), CapacityExceededException);

    SpaTreatment massage("Massage", 60, Money(5000));
    CHECK(massage.name() == "Massage");
    CHECK(massage.durationMinutes() == 60);
    CHECK(massage.price().cents() == 5000);
    CHECK(massage.priceForGuest(fx.guest).cents() == 5000);
    CHECK(massage.endMinute(30) == 90);
    CHECK_THROWS(massage.endMinute(-1), InvalidDataException);
    CHECK_THROWS(SpaTreatment("", 60, Money(100)), InvalidDataException);
    CHECK_THROWS(SpaTreatment("Sauna", 0, Money(100)), InvalidDataException);

    fx.guest.earnPointsForStay(20);
    CHECK(fx.card.tier() == LoyaltyTier::Silver);
    CHECK(massage.priceForGuest(fx.guest).cents() == 4750);
    fx.guest.earnPointsForStay(20);
    CHECK(fx.card.tier() == LoyaltyTier::Gold);
    CHECK(massage.priceForGuest(fx.guest).cents() == 4500);

    SpaBooking first(massage, fx.guest, 30);
    CHECK(first.startMinute() == 30);
    CHECK(first.endMinute() == 90);
    CHECK(first.cost().cents() == 4500);
    SpaBooking inside(massage, fx.guest, 80);
    SpaBooking boundary(massage, fx.guest, 90);
    SpaTreatment quick("Quick", 20, Money(1000));
    SpaBooking early(quick, fx.guest, 10);
    CHECK(first.overlaps(inside));
    CHECK(inside.overlaps(first));
    CHECK(!first.overlaps(boundary));
    CHECK(!first.overlaps(early));
    CHECK(!early.overlaps(first));
    CHECK_THROWS(SpaBooking(massage, fx.guest, -1), InvalidDataException);
}

TEST_CASE(shuttleReviewNotificationComplaint) {
    GuestFixture fx;
    Guest& guest = fx.guest;

    ShuttleTransfer transfer(guest, "Airport", Money(3000));
    CHECK(&transfer.guest() == &guest);
    CHECK(transfer.destination() == "Airport");
    CHECK(transfer.price().cents() == 3000);
    CHECK(!transfer.isConfirmed());
    CHECK_THROWS(transfer.cancel(), InvalidStatusTransitionException);
    CHECK_THROWS(transfer.toInvoiceItem(), InvalidStatusTransitionException);
    transfer.confirm();
    CHECK(transfer.isConfirmed());
    CHECK_THROWS(transfer.confirm(), InvalidStatusTransitionException);
    InvoiceItem transferItem = transfer.toInvoiceItem();
    CHECK(transferItem.quantity() == 1);
    CHECK(transferItem.total().cents() == 3000);
    CHECK(transferItem.description().find("Airport") != std::string::npos);
    transfer.cancel();
    CHECK(!transfer.isConfirmed());
    CHECK_THROWS(ShuttleTransfer(guest, "", Money(100)), InvalidDataException);

    Review review(guest, 5, "Great stay", Date(10));
    CHECK(review.rating() == 5);
    CHECK(review.isPositive());
    CHECK(review.summary().find("Ivan Petrov") != std::string::npos);
    CHECK(review.summary().find("5/5") != std::string::npos);
    CHECK(!Review(guest, 3, "Okay", Date(10)).isPositive());
    CHECK_THROWS(Review(guest, 0, "Bad", Date(10)), InvalidDataException);
    CHECK_THROWS(Review(guest, 6, "Bad", Date(10)), InvalidDataException);
    CHECK_THROWS(Review(guest, 4, "", Date(10)), InvalidDataException);

    Notification notification(guest, "Short");
    CHECK(!notification.isSent());
    CHECK(notification.preview() == "Short");
    notification.send();
    CHECK(notification.isSent());
    CHECK_THROWS(notification.send(), InvalidStatusTransitionException);
    Notification longNotification(guest, "This message is definitely longer than twenty chars");
    CHECK(longNotification.preview().size() == 23);
    CHECK(longNotification.preview().substr(20) == "...");
    CHECK_THROWS(Notification(guest, ""), InvalidDataException);

    Person person("Anna", "Sidorova", 29, kContact);
    Employee base(person, 10, "manager", Money(50000), Date(0));
    Manager manager(base, "front office", Money(1000));
    Complaint complaint(guest, "Noise at night");
    CHECK(complaint.isOpen());
    CHECK(complaint.description() == "Noise at night");
    CHECK(complaint.compensation().isZero());
    CHECK(complaint.needsEscalation());
    CHECK_THROWS(complaint.resolve(Money(500)), InvalidStatusTransitionException);
    complaint.escalateTo(manager);
    CHECK(!complaint.needsEscalation());
    CHECK_THROWS(complaint.escalateTo(manager), InvalidStatusTransitionException);
    complaint.resolve(Money(500));
    CHECK(!complaint.isOpen());
    CHECK(complaint.compensation().cents() == 500);
    CHECK_THROWS(complaint.resolve(Money(500)), InvalidStatusTransitionException);
    CHECK_THROWS(complaint.escalateTo(manager), InvalidStatusTransitionException);
    CHECK_THROWS(Complaint(guest, ""), InvalidDataException);
}

TEST_CASE(hotelBookingAndOccupancy) {
    Address address("Lenina 1", "Moscow", "Russia", "123456");
    CancellationPolicy policy(2, 50);
    Hotel hotel("Grand", address, policy);
    CHECK(hotel.name() == "Grand");
    CHECK(hotel.address().city() == "Moscow");
    CHECK(hotel.policy().penaltyPercent() == 50);
    CHECK(hotel.roomCount() == 0);
    CHECK_THROWS(Hotel("", address, policy), InvalidDataException);

    RoomType type("Standard", 2, Money(10000));
    Room room101(101, 1, type);
    Room room102(102, 1, type);
    Floor floor(1);
    floor.addRoom(room101);
    floor.addRoom(room102);
    hotel.addFloor(floor);
    CHECK(hotel.roomCount() == 2);
    CHECK(hotel.allRooms().size() == 2);
    Room& hotelRoom = hotel.findRoom(101);
    CHECK(&hotelRoom == &room101);
    CHECK_THROWS(hotel.findRoom(999), RoomNotFoundException);

    GuestFixture fx;
    hotel.registerGuest(fx.guest);
    Guest& hotelGuest = hotel.findGuest(1);
    CHECK(&hotelGuest == &fx.guest);
    CHECK_THROWS(hotel.registerGuest(fx.guest), InvalidDataException);
    CHECK_THROWS(hotel.findGuest(99), GuestNotFoundException);

    Reservation& first = hotel.book(1, 2, DateRange(Date(10), Date(12)));
    CHECK(first.id() == 1);
    CHECK(first.status() == ReservationStatus::Pending);
    CHECK(first.room().number() == 101);
    CHECK(&first.guest() == &fx.guest);
    CHECK(hotel.reservations().size() == 1);
    CHECK(!hotel.isRoomFree(room101, DateRange(Date(11), Date(13))));
    CHECK(!hotel.isRoomFree(room101, DateRange(Date(10), Date(12))));
    CHECK(hotel.isRoomFree(room101, DateRange(Date(12), Date(14))));
    Room& freeRoom = hotel.findFreeRoom(2, DateRange(Date(11), Date(13)));
    CHECK(&freeRoom == &room102);

    Reservation& second = hotel.book(1, 2, DateRange(Date(11), Date(13)));
    CHECK(second.id() == 2);
    CHECK(second.room().number() == 102);
    CHECK_THROWS(hotel.book(1, 2, DateRange(Date(11), Date(12))), RoomNotAvailableException);
    Reservation& foundReservation = hotel.findReservation(1);
    CHECK(&foundReservation == &first);
    CHECK_THROWS(hotel.findReservation(99), ReservationNotFoundException);

    OccupancyReport report(hotel, Date(11));
    CHECK(report.bookedRooms() == 2);
    CHECK(report.occupancyPercent() == 100);
    CHECK(report.expectedRevenue().cents() == 40000);
    CHECK(OccupancyReport(hotel, Date(13)).bookedRooms() == 0);

    CHECK(hotel.cancelReservation(1, Date(10)).cents() == 10000);
    CHECK(first.status() == ReservationStatus::Cancelled);
    CHECK(report.bookedRooms() == 1);
    CHECK(report.occupancyPercent() == 50);
    CHECK(report.expectedRevenue().cents() == 20000);
    CHECK(hotel.cancelReservation(2, Date(8)).cents() == 0);
    CHECK(report.bookedRooms() == 0);
    CHECK(report.occupancyPercent() == 0);
    CHECK(report.expectedRevenue().isZero());
    CHECK_THROWS(hotel.cancelReservation(99, Date(8)), ReservationNotFoundException);
}

TEST_CASE(shiftScheduleAndHousekeeping) {
    Person person1("Anna", "Sidorova", 29, kContact);
    Person person2("Petr", "Petrov", 35, kContact);
    Employee first(person1, 10, "porter", Money(30000), Date(0));
    Employee second(person2, 11, "housekeeper", Money(25000), Date(0));

    ShiftSchedule schedule(2);
    CHECK(schedule.shiftsOf(10) == 0);
    CHECK(!schedule.isWorking(10, Date(1)));
    schedule.assign(first, Date(1));
    CHECK(schedule.shiftsOf(10) == 1);
    CHECK(schedule.isWorking(10, Date(1)));
    CHECK(!schedule.isWorking(10, Date(2)));
    CHECK_THROWS(schedule.assign(first, Date(1)), EmployeeNotAvailableException);
    schedule.assign(first, Date(2));
    CHECK_THROWS(schedule.assign(first, Date(3)), EmployeeNotAvailableException);
    schedule.cancel(first, Date(1));
    CHECK(schedule.shiftsOf(10) == 1);
    CHECK(!schedule.isWorking(10, Date(1)));
    CHECK_THROWS(schedule.cancel(first, Date(1)), EmployeeNotAvailableException);
    CHECK_THROWS(ShiftSchedule(0), InvalidDataException);

    RoomType type("Standard", 2, Money(10000));
    Room room(201, 2, type);
    Housekeeper housekeeper(second, 2);
    CHECK(housekeeper.assignedFloor() == 2);
    CHECK(housekeeper.tasksDone() == 0);
    CHECK(housekeeper.isAssignedTo(2));
    housekeeper.assignFloor(3);
    CHECK(housekeeper.isAssignedTo(3));
    CHECK_THROWS(housekeeper.assignFloor(0), InvalidDataException);
    CHECK_THROWS(Housekeeper(second, 0), InvalidDataException);

    CleaningTask task(room, housekeeper);
    CHECK(!task.isDone());
    CHECK_THROWS(task.complete(), InvalidDataException);
    CHECK_THROWS(task.reassign(housekeeper), InvalidDataException);
    housekeeper.assignFloor(2);
    task.complete();
    CHECK(task.isDone());
    CHECK(housekeeper.tasksDone() == 1);
    CHECK(room.isAvailable());
    CHECK_THROWS(task.complete(), InvalidStatusTransitionException);
    CHECK_THROWS(task.reassign(housekeeper), InvalidStatusTransitionException);

    room.occupy();
    room.release();
    CHECK(room.status() == RoomStatus::Cleaning);
    CleaningTask cleaning(room, housekeeper);
    cleaning.complete();
    CHECK(room.isAvailable());
    CHECK(housekeeper.tasksDone() == 2);

    InventoryItem soap("Soap", 5, 2);
    CHECK(soap.name() == "Soap");
    CHECK(soap.quantity() == 5);
    CHECK(soap.minimumLevel() == 2);
    CHECK(!soap.needsRestock());
    soap.consume(3);
    CHECK(soap.quantity() == 2);
    CHECK(soap.needsRestock());
    CHECK_THROWS(soap.consume(3), InvalidDataException);
    CHECK_THROWS(soap.consume(0), InvalidDataException);
    soap.restock(5);
    CHECK(soap.quantity() == 7);
    CHECK(!soap.needsRestock());
    CHECK_THROWS(soap.restock(0), InvalidDataException);
    CHECK_THROWS(InventoryItem("", 5, 2), InvalidDataException);
    CHECK_THROWS(InventoryItem("Soap", -1, 2), InvalidDataException);
    CHECK_THROWS(InventoryItem("Soap", 5, -1), InvalidDataException);
}

TEST_CASE(maintenanceAndLostItem) {
    Person person("Petr", "Petrov", 35, kContact);
    Employee base(person, 11, "technician", Money(30000), Date(0));
    Technician electrician(base, "электрика");
    CHECK(electrician.specialty() == "электрика");
    CHECK(electrician.requestsClosed() == 0);
    CHECK(electrician.canHandle("электрика"));
    CHECK(!electrician.canHandle("сантехника"));
    CHECK_THROWS(Technician(base, ""), InvalidDataException);

    Technician plumber(base, "сантехника");
    RoomType type("Standard", 2, Money(10000));
    Room room(101, 1, type);
    room.sendToMaintenance();
    CHECK(room.status() == RoomStatus::Maintenance);
    MaintenanceRequest request(1, room, "Leak");
    CHECK(request.id() == 1);
    CHECK(!request.isResolved());
    CHECK(request.cost().isZero());
    CHECK_THROWS(request.resolve(Money(1000)), InvalidStatusTransitionException);
    CHECK_THROWS(request.assign(electrician), InvalidDataException);
    request.assign(plumber);
    request.resolve(Money(1500));
    CHECK(request.isResolved());
    CHECK(request.cost().cents() == 1500);
    CHECK(plumber.requestsClosed() == 1);
    CHECK(room.isAvailable());
    CHECK_THROWS(request.resolve(Money(1000)), InvalidStatusTransitionException);
    CHECK_THROWS(request.assign(plumber), InvalidStatusTransitionException);
    CHECK_THROWS(MaintenanceRequest(0, room, "Leak"), InvalidDataException);
    CHECK_THROWS(MaintenanceRequest(1, room, ""), InvalidDataException);

    LostItem item("Umbrella", room, Date(10));
    CHECK(item.description() == "Umbrella");
    CHECK(item.room().number() == 101);
    CHECK(item.foundDate() == Date(10));
    CHECK(!item.isClaimed());
    CHECK(item.daysStored(Date(15)) == 5);
    CHECK(!item.isExpired(Date(100)));
    CHECK(item.isExpired(Date(101)));
    CHECK_THROWS(item.daysStored(Date(9)), InvalidDataException);
    item.claim();
    CHECK(item.isClaimed());
    CHECK_THROWS(item.claim(), InvalidStatusTransitionException);
    CHECK_THROWS(LostItem("", room, Date(10)), InvalidDataException);
}

}  // namespace

int main() {
    int failedTests = 0;
    for (const TestCase& test : registry()) {
        const int before = g_failures;
        try {
            test.run();
        } catch (const std::exception& e) {
            fail(__FILE__, __LINE__, std::string("unexpected exception in ") + test.name + ": " + e.what());
        } catch (...) {
            fail(__FILE__, __LINE__, std::string("unexpected unknown exception in ") + test.name);
        }
        if (g_failures != before) {
            ++failedTests;
            std::cerr << "[FAILED] " << test.name << '\n';
        } else {
            std::cout << "[ OK ] " << test.name << '\n';
        }
    }
    std::cout << (static_cast<int>(registry().size()) - failedTests) << "/" << registry().size()
              << " tests passed\n";
    return failedTests == 0 ? 0 : 1;
}
