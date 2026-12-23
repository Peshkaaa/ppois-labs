#pragma once
#include <stdexcept>
#include <string>

// Базовое исключение системы управления заводом
class FactoryException : public std::runtime_error {
public:
    explicit FactoryException(const std::string& msg) : std::runtime_error(msg) {}
};

#define FACTORY_EXCEPTION(Name)                                   \
    class Name : public FactoryException {                        \
    public:                                                       \
        explicit Name(const std::string& msg)                     \
            : FactoryException(std::string(#Name ": ") + msg) {}  \
    };

FACTORY_EXCEPTION(InvalidDataException)
FACTORY_EXCEPTION(InsufficientFundsException)
FACTORY_EXCEPTION(InsufficientStockException)
FACTORY_EXCEPTION(StorageOverflowException)
FACTORY_EXCEPTION(MachineUnavailableException)
FACTORY_EXCEPTION(MaintenanceRequiredException)
FACTORY_EXCEPTION(UnqualifiedWorkerException)
FACTORY_EXCEPTION(ShiftConflictException)
FACTORY_EXCEPTION(InvalidOrderStateException)
FACTORY_EXCEPTION(QualityCheckFailedException)
FACTORY_EXCEPTION(AccessDeniedException)
FACTORY_EXCEPTION(SafetyViolationException)
FACTORY_EXCEPTION(ItemNotFoundException)
