#pragma once
#include <stdexcept>
#include <string>

// Базовое исключение гостиницы
class HotelException : public std::runtime_error {
public:
    explicit HotelException(const std::string& msg) : std::runtime_error(msg) {}
};

#define HOTEL_EXCEPTION(Name)                                        \
    class Name : public HotelException {                             \
    public:                                                          \
        explicit Name(const std::string& msg)                        \
            : HotelException(std::string(#Name ": ") + msg) {}       \
    };

HOTEL_EXCEPTION(InvalidDataException)
HOTEL_EXCEPTION(InvalidDateRangeException)
HOTEL_EXCEPTION(RoomNotAvailableException)
HOTEL_EXCEPTION(RoomNotFoundException)
HOTEL_EXCEPTION(ReservationNotFoundException)
HOTEL_EXCEPTION(GuestNotFoundException)
HOTEL_EXCEPTION(InsufficientFundsException)
HOTEL_EXCEPTION(InvalidPaymentException)
HOTEL_EXCEPTION(CapacityExceededException)
HOTEL_EXCEPTION(InvalidStatusTransitionException)
HOTEL_EXCEPTION(CancellationNotAllowedException)
HOTEL_EXCEPTION(InvalidPromoCodeException)
HOTEL_EXCEPTION(EmployeeNotAvailableException)
HOTEL_EXCEPTION(ExpiredDocumentException)
