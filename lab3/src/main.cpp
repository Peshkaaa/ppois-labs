#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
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

#include "management.hpp"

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

bool parseNumber(const std::string& input, double& result) {
    std::string text = trim(input);
    if (text.empty()) return false;
    std::replace(text.begin(), text.end(), ',', '.');
    char* end = nullptr;
    const double value = std::strtod(text.c_str(), &end);
    if (end == text.c_str() || *end != '\0' || !std::isfinite(value)) return false;
    result = value;
    return true;
}

std::string formatNumber(double value, int precision = 2) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(precision) << value;
    return out.str();
}

template <typename T>
T& atIndex(std::vector<T>& items, int number, const std::string& what) {
    if (number < 1 || number > static_cast<int>(items.size())) {
        throw InvalidDataException(what + " не найден: " + std::to_string(number));
    }
    return items[static_cast<std::size_t>(number - 1)];
}

}  // namespace

class FactoryApp {
    struct AccountEntry {
        std::string label;
        std::string iban;
        std::unique_ptr<BankAccount> account;
    };
    struct SupplierEntry {
        std::unique_ptr<Supplier> supplier;
        int accountNumber = 0;
    };
    struct CustomerEntry {
        std::unique_ptr<Customer> customer;
        int accountNumber = 0;
    };
    struct CardEntry {
        std::unique_ptr<AccessCard> card;
        std::string owner;
        bool blocked = false;
    };
    struct TicketEntry {
        std::unique_ptr<MaintenanceTicket> ticket;
        int machineNumber = 0;
        std::string issue;
        bool closed = false;
        double cost = 0;
    };
    struct OrderEntry {
        std::unique_ptr<ProductionOrder> order;
        int bomNumber = 0;
        bool launched = false;
    };
    struct BatchEntry {
        std::unique_ptr<ProductBatch> batch;
        bool approved = false;
        bool shipped = false;
    };
    struct DefectEntry {
        std::unique_ptr<DefectReport> report;
        std::string description;
        int severity = 1;
        bool resolved = false;
        std::string assignee;
    };
    struct LabEntry {
        std::string name;
        double minStrength = 0;
        std::unique_ptr<LabTest> test;
    };
    struct PurchaseEntry {
        std::unique_ptr<PurchaseOrder> order;
        int supplierNumber = 0;
        int materialNumber = 0;
        int quantity = 0;
        bool paid = false;
        bool received = false;
    };
    struct SalesEntry {
        std::unique_ptr<SalesOrder> order;
        int customerNumber = 0;
        std::unique_ptr<Invoice> invoice;
        bool fulfilled = false;
    };
    struct TruckEntry {
        std::unique_ptr<Truck> truck;
        std::string plate;
        double maxLoad = 0;
        int trips = 0;
    };
    struct DeliveryEntry {
        std::unique_ptr<Delivery> delivery;
        int truckNumber = 0;
        double distanceKm = 0;
        std::string destination;
        bool departed = false;
    };
    struct IncidentEntry {
        std::unique_ptr<Incident> incident;
        int severity = 1;
        bool investigated = false;
    };

public:
    FactoryApp()
        : currentYear_(2026),
          nextEmployeeId_(1),
          raw_("Сырьё", 12, 5000),
          ready_("Готовая продукция", 12, 5000),
          plan_(1),
          cost_(0.25),
          energy_(6.5),
          briefing_("Вводный инструктаж по охране труда"),
          workshop_("Цех №1") {
        seed();
    }

    void run() {
        std::cout << "=============================================\n"
                  << "  Завод «Северный машиностроительный» — консоль управления\n"
                  << "=============================================\n"
                  << "Загружены демонстрационные данные. Текущий год: " << currentYear_ << ".\n";
        bool running = true;
        while (running) {
            printMainMenu();
            try {
                switch (askInt("Выберите пункт")) {
                    case 0: running = false; break;
                    case 1: staffMenu(); break;
                    case 2: warehouseMenu(); break;
                    case 3: equipmentMenu(); break;
                    case 4: productionMenu(); break;
                    case 5: qualityMenu(); break;
                    case 6: commerceMenu(); break;
                    case 7: financeMenu(); break;
                    case 8: safetyMenu(); break;
                    case 9: showReport(); break;
                    case 10: changeYear(); break;
                    default: std::cout << "Неизвестный пункт меню.\n";
                }
            } catch (const InputEnded&) {
                std::cout << "\nВвод завершён. Выход из программы.\n";
                running = false;
            } catch (const FactoryException& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            }
        }
        std::cout << "До встречи!\n";
    }

private:
    void seed() {
        accounts_.push_back(AccountEntry{"Основной счёт завода", "NL01",
                                         std::make_unique<BankAccount>("NL01", 1000000)});
        accounts_.push_back(AccountEntry{"Счёт поставщика 1", "NL02",
                                         std::make_unique<BankAccount>("NL02", 0)});
        accounts_.push_back(AccountEntry{"Счёт клиента 1", "NL03",
                                         std::make_unique<BankAccount>("NL03", 400000)});
        accounts_.push_back(AccountEntry{"Зарплатный счёт", "NL04",
                                         std::make_unique<BankAccount>("NL04", 0)});
        accounts_.push_back(AccountEntry{"Счёт поставщика 2", "NL05",
                                         std::make_unique<BankAccount>("NL05", 0)});
        accounts_.push_back(AccountEntry{"Счёт клиента 2", "NL06",
                                         std::make_unique<BankAccount>("NL06", 150000)});

        suppliers_.push_back(SupplierEntry{
            std::make_unique<Supplier>("МеталлТорг", accountAt(2)), 2});
        suppliers_.push_back(SupplierEntry{
            std::make_unique<Supplier>("ПолимерПлюс", accountAt(5)), 5});
        customers_.push_back(CustomerEntry{
            std::make_unique<Customer>("АвтоПром", accountAt(3)), 3});
        customers_.push_back(CustomerEntry{
            std::make_unique<Customer>("СтройТех", accountAt(6)), 6});

        materials_.push_back(std::make_unique<Material>("ST", "Сталь", 120, 2));
        materials_.push_back(std::make_unique<Material>("AL", "Алюминий", 200, 1.5));
        materials_.push_back(std::make_unique<Material>("PL", "Пластик", 60, 0.4));

        products_.push_back(std::make_unique<Product>("GR", "Шестерня", 500));
        products_.push_back(std::make_unique<Product>("SH", "Вал", 850));
        products_.push_back(std::make_unique<Product>("KR", "Корпус", 1200));

        auto worker1Ptr = std::make_unique<Worker>("Иванов", nextEmployeeId_++, 1000, 2);
        Worker& worker1 = *worker1Ptr;
        employees_.push_back(std::move(worker1Ptr));

        auto engineer2Ptr = std::make_unique<Engineer>("Петров", nextEmployeeId_++, 1500, "mechanics");
        Engineer& engineer2 = *engineer2Ptr;
        employees_.push_back(std::move(engineer2Ptr));

        auto worker3Ptr = std::make_unique<Worker>("Сидоров", nextEmployeeId_++, 1100, 1.5);
        Worker& worker3 = *worker3Ptr;
        employees_.push_back(std::move(worker3Ptr));

        auto engineer4Ptr = std::make_unique<Engineer>("Смирнов", nextEmployeeId_++, 1600, "cnc");
        employees_.push_back(std::move(engineer4Ptr));

        const TrainingCourse cncCourse("cnc", 40, 3);
        cncCourse.certify(worker1, 40, currentYear_);
        cncCourse.certify(worker3, 40, currentYear_);
        const TrainingCourse roboticsCourse("robotics", 30, 3);
        roboticsCourse.certify(worker1, 30, currentYear_);

        shifts_.push_back(std::make_unique<Shift>("дневная", 8, 16));
        shifts_.push_back(std::make_unique<Shift>("вечерняя", 16, 24));
        schedule_.addShift(*shifts_[0]);
        schedule_.addShift(*shifts_[1]);
        schedule_.scheduleEmployee(worker1, *shifts_[0]);
        schedule_.scheduleEmployee(engineer2, *shifts_[0]);
        schedule_.scheduleEmployee(worker3, *shifts_[1]);

        cards_.push_back(CardEntry{std::make_unique<AccessCard>(worker1), worker1.name(), false});
        cards_.back().card->grant("цех");
        cards_.back().card->grant("склад");
        cards_.push_back(CardEntry{std::make_unique<AccessCard>(engineer2), engineer2.name(), false});
        cards_.back().card->grant("цех");
        cards_.back().card->grant("лаборатория");

        auto cnc1Ptr = std::make_unique<CncMachine>("CNC-1", 5);
        cnc1Ptr->loadProgram("G01 X10");
        Sensor temperature("температура", 80);
        temperature.read(60);
        cnc1Ptr->attachSensor(temperature);
        machines_.push_back(std::move(cnc1Ptr));

        auto cnc2Ptr = std::make_unique<CncMachine>("CNC-2", 3);
        cnc2Ptr->loadProgram("G02 X5");
        Sensor vibration("вибрация", 10);
        vibration.read(4);
        cnc2Ptr->attachSensor(vibration);
        machines_.push_back(std::move(cnc2Ptr));

        auto robotPtr = std::make_unique<IndustrialRobot>("ROBOT-1", 120);
        robotPtr->closeCage();
        machines_.push_back(std::move(robotPtr));

        lines_.push_back(std::make_unique<ProductionLine>("Линия 1"));
        lines_.back()->install(*machines_[0]);
        lines_.back()->install(*machines_[2]);
        lines_.back()->start();
        lines_.push_back(std::make_unique<ProductionLine>("Линия 2"));
        lines_.back()->install(*machines_[1]);
        lines_.back()->start();
        workshop_.addLine(*lines_[0]);
        workshop_.addLine(*lines_[1]);
        workshop_.hire(worker1);
        workshop_.hire(worker3);

        auto gearBom = std::make_unique<BillOfMaterials>(productAt(1));
        gearBom->addLine(BomLine(materialAt(1), 3));
        gearBom->addLine(BomLine(materialAt(3), 2));
        boms_.push_back(std::move(gearBom));
        auto shaftBom = std::make_unique<BillOfMaterials>(productAt(2));
        shaftBom->addLine(BomLine(materialAt(1), 5));
        boms_.push_back(std::move(shaftBom));

        auto firstPurchase = std::make_unique<PurchaseOrder>(supplierAt(1), materialAt(1), 200);
        firstPurchase->pay(accountAt(1));
        firstPurchase->receive(raw_);
        purchases_.push_back(PurchaseEntry{std::move(firstPurchase), 1, 1, 200, true, true});
        raw_.store("PL", 120);
        raw_.store("AL", 80);
        ready_.store("GR", 20);

        spareParts_.push_back(std::make_unique<SparePart>("BRG-7", 6, 30));
        spareParts_.push_back(std::make_unique<SparePart>("FLT-2", 2, 45));

        standards_.push_back(std::make_unique<QualityStandard>("ISO-9001", 0.05));
        standards_.push_back(std::make_unique<QualityStandard>("ГОСТ", 0.03));
        inspector_ = std::make_unique<QualityInspector>(engineer2);

        auto firstOrder = std::make_unique<ProductionOrder>(bomAt(1), 20);
        firstOrder->launch(raw_);
        orders_.push_back(OrderEntry{std::move(firstOrder), 1, true});
        plan_.include(*orders_[0].order);

        auto firstSale = std::make_unique<SalesOrder>(customerAt(1));
        firstSale->addItem(OrderItem(productAt(1), 10));
        auto firstInvoice = std::make_unique<Invoice>(firstSale->makeInvoice(0.2));
        sales_.push_back(SalesEntry{std::move(firstSale), 1, std::move(firstInvoice), false});

        trucks_.push_back(TruckEntry{
            std::make_unique<Truck>("А123ВС", 10000), "А123ВС", 10000, 0});
        trucks_.push_back(TruckEntry{
            std::make_unique<Truck>("В456ЕК", 5000), "В456ЕК", 5000, 0});

        audit_ = std::make_unique<InventoryAudit>(currentYear_);
        for (const auto& material : materials_) {
            audit_->recordCount(*material, raw_.stockOf(material->code()));
        }

        budget_.allocate("производство", 100000);
        budget_.allocate("логистика", 50000);
        budget_.allocate("персонал", 200000);
        budgetItems_ = {"производство", "логистика", "персонал"};

        gears_.push_back(std::make_unique<ProtectiveGear>("каска", 10));
        gears_.push_back(std::make_unique<ProtectiveGear>("перчатки", 5));
        gears_.push_back(std::make_unique<ProtectiveGear>("очки", 8));

        payroll_.enroll(worker1);
        payroll_.enroll(engineer2);
        payrollEmployeeIds_ = {worker1.id(), engineer2.id()};

        briefing_.sign(worker1);
        briefing_.sign(engineer2);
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

    static int askIndex(const std::string& prompt, int count) {
        while (true) {
            const int value = askInt(prompt);
            if (value >= 1 && value <= count) return value;
            std::cout << "Ошибка: введите число от 1 до " << count << ".\n";
        }
    }

    static double askNumber(const std::string& prompt) {
        while (true) {
            double value = 0;
            if (parseNumber(askText(prompt), value)) return value;
            std::cout << "Ошибка: введите число, например 120 или 12.5.\n";
        }
    }

    Material& materialAt(int number) { return *atIndex(materials_, number, "Материал"); }
    Product& productAt(int number) { return *atIndex(products_, number, "Изделие"); }
    Shift& shiftAt(int number) { return *atIndex(shifts_, number, "Смена"); }
    Machine& machineAt(int number) { return *atIndex(machines_, number, "Станок"); }
    SparePart& sparePartAt(int number) { return *atIndex(spareParts_, number, "Запчасть"); }
    ProductionLine& lineAt(int number) { return *atIndex(lines_, number, "Линия"); }
    BillOfMaterials& bomAt(int number) { return *atIndex(boms_, number, "Спецификация"); }
    OrderEntry& orderAt(int number) { return atIndex(orders_, number, "Заказ"); }
    BatchEntry& batchAt(int number) { return atIndex(batches_, number, "Партия"); }
    QualityStandard& standardAt(int number) { return *atIndex(standards_, number, "Стандарт"); }
    DefectEntry& defectAt(int number) { return atIndex(defects_, number, "Дефект"); }
    LabEntry& labAt(int number) { return atIndex(labTests_, number, "Испытание"); }
    PurchaseEntry& purchaseAt(int number) { return atIndex(purchases_, number, "Закупка"); }
    SalesEntry& saleAt(int number) { return atIndex(sales_, number, "Заказ клиента"); }
    TruckEntry& truckAt(int number) { return atIndex(trucks_, number, "Грузовик"); }
    DeliveryEntry& deliveryAt(int number) { return atIndex(deliveries_, number, "Рейс"); }
    TicketEntry& ticketAt(int number) { return atIndex(tickets_, number, "Заявка"); }
    CardEntry& cardAt(int number) { return atIndex(cards_, number, "Пропуск"); }
    IncidentEntry& incidentAt(int number) { return atIndex(incidents_, number, "Происшествие"); }
    BankAccount& accountAt(int number) { return *atIndex(accounts_, number, "Счёт").account; }
    Supplier& supplierAt(int number) { return *atIndex(suppliers_, number, "Поставщик").supplier; }
    SupplierEntry& supplierAtEntry(int number) { return atIndex(suppliers_, number, "Поставщик"); }
    Customer& customerAt(int number) { return *atIndex(customers_, number, "Клиент").customer; }
    ProtectiveGear& gearAt(int number) { return *atIndex(gears_, number, "СИЗ"); }

    Employee& findEmployee(int id) {
        for (const auto& employee : employees_) {
            if (employee->id() == id) return *employee;
        }
        throw ItemNotFoundException("сотрудник " + std::to_string(id));
    }

    Worker& workerById(int id) {
        Employee& employee = findEmployee(id);
        Worker* worker = dynamic_cast<Worker*>(&employee);
        if (worker == nullptr) throw InvalidDataException("сотрудник не является рабочим: " + std::to_string(id));
        return *worker;
    }

    Engineer& engineerById(int id) {
        Employee& employee = findEmployee(id);
        Engineer* engineer = dynamic_cast<Engineer*>(&employee);
        if (engineer == nullptr) throw InvalidDataException("сотрудник не является инженером: " + std::to_string(id));
        return *engineer;
    }

    Warehouse& chooseWarehouse(const std::string& prompt) {
        while (true) {
            const int choice = askInt(prompt + " (1 — " + raw_.name() + ", 2 — " + ready_.name() + ")");
            if (choice == 1) return raw_;
            if (choice == 2) return ready_;
            std::cout << "Ошибка: выберите 1 или 2.\n";
        }
    }

    void printMainMenu() {
        std::cout << "\n=== Завод | текущий год: " << currentYear_ << " ===\n"
                  << " 1. Персонал, обучение и пропуска\n"
                  << " 2. Склады, материалы и инвентаризация\n"
                  << " 3. Оборудование, ремонт и простои\n"
                  << " 4. Производство\n"
                  << " 5. Качество и лаборатория\n"
                  << " 6. Закупки, продажи и доставка\n"
                  << " 7. Финансы, бюджет и энергия\n"
                  << " 8. Охрана труда и уведомления\n"
                  << " 9. Отчёт и сводка\n"
                  << "10. Изменить текущий год\n"
                  << " 0. Выход\n";
    }

    void staffMenu() {
        while (true) {
            std::cout << "\n--- Персонал, обучение и пропуска ---\n"
                      << " 1. Показать сотрудников\n"
                      << " 2. Нанять рабочего\n"
                      << " 3. Нанять инженера\n"
                      << " 4. Обучить сотрудника\n"
                      << " 5. Проверить навык сотрудника\n"
                      << " 6. Повысить оклад\n"
                      << " 7. Показать смены\n"
                      << " 8. Добавить смену\n"
                      << " 9. Назначить сотрудника на смену\n"
                      << "10. Показать часы сотрудника в графике\n"
                      << "11. Пропуска\n"
                      << " 0. Назад\n";
            try {
                switch (askInt("Действие")) {
                    case 0: return;
                    case 1: showEmployees(); break;
                    case 2: hireWorker(); break;
                    case 3: hireEngineer(); break;
                    case 4: trainEmployee(); break;
                    case 5: checkEmployeeSkill(); break;
                    case 6: raiseEmployeeSalary(); break;
                    case 7: showShifts(); break;
                    case 8: addShift(); break;
                    case 9: scheduleEmployee(); break;
                    case 10: showEmployeeHours(); break;
                    case 11: accessCardsMenu(); break;
                    default: std::cout << "Неизвестный пункт меню.\n";
                }
            } catch (const FactoryException& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            }
        }
    }

    void showEmployees() {
        std::cout << "\nСотрудники:\n";
        for (const auto& employeePtr : employees_) {
            const Employee& employee = *employeePtr;
            const Worker* worker = dynamic_cast<const Worker*>(&employee);
            const Engineer* engineer = dynamic_cast<const Engineer*>(&employee);
            std::string role = "сотрудник";
            if (worker != nullptr) role = "рабочий";
            else if (engineer != nullptr) role = "инженер";
            std::cout << "  #" << employee.id() << " | " << employee.name()
                      << " | " << role
                      << " | оклад " << formatNumber(employee.salary())
                      << " | к выплате " << formatNumber(employee.calculatePay())
                      << " | стаж " << employee.experienceYears(currentYear_) << " лет"
                      << " | навык cnc: " << (employee.hasSkill("cnc", currentYear_) ? "да" : "нет");
            if (worker != nullptr) {
                std::cout << " | состояние: " << (worker->isExhausted() ? "истощён" : "в норме");
            }
            if (engineer != nullptr) {
                std::cout << " | механик: " << (engineer->canService("mechanics") ? "да" : "нет");
            }
            std::cout << "\n";
        }
    }

    void hireWorker() {
        const std::string name = askText("Имя рабочего");
        const double salary = askNumber("Оклад");
        const double bonus = askNumber("Премия за единицу продукции");
        if (bonus < 0) throw InvalidDataException("премия не может быть отрицательной");
        const int id = nextEmployeeId_;
        employees_.push_back(std::make_unique<Worker>(name, id, salary, bonus));
        ++nextEmployeeId_;
        std::cout << "Нанят рабочий #" << id << ": " << name << "\n";
    }

    void hireEngineer() {
        const std::string name = askText("Имя инженера");
        const double salary = askNumber("Оклад");
        const std::string specialization = askText("Специализация (например, mechanics или cnc)");
        const int id = nextEmployeeId_;
        employees_.push_back(std::make_unique<Engineer>(name, id, salary, specialization));
        ++nextEmployeeId_;
        std::cout << "Нанят инженер #" << id << ": " << name << " (" << specialization << ")\n";
    }

    void trainEmployee() {
        Employee& employee = findEmployee(askInt("ID сотрудника"));
        const std::string skill = askText("Навык");
        const int requiredHours = askInt("Требуемые часы курса");
        const int attendedHours = askInt("Посещённые часы");
        const int validityYears = askInt("Срок действия сертификата, лет");
        if (requiredHours <= 0 || validityYears <= 0) {
            throw InvalidDataException("часы курса и срок действия должны быть положительными");
        }
        const TrainingCourse course(skill, requiredHours, validityYears);
        if (course.certify(employee, attendedHours, currentYear_)) {
            std::cout << "Сертификат по навыку «" << skill << "» выдан: " << employee.name()
                      << " (действует до " << currentYear_ + validityYears << " года)\n";
        } else {
            std::cout << "Часов недостаточно: нужно " << requiredHours
                      << ", посещено " << attendedHours << "\n";
        }
    }

    void checkEmployeeSkill() {
        const Employee& employee = findEmployee(askInt("ID сотрудника"));
        const std::string skill = askText("Навык");
        std::cout << employee.name() << " (" << currentYear_ << "): навык «" << skill << "» — "
                  << (employee.hasSkill(skill, currentYear_) ? "есть" : "нет") << "\n";
    }

    void raiseEmployeeSalary() {
        Employee& employee = findEmployee(askInt("ID сотрудника"));
        employee.raiseSalary(askNumber("Процент повышения"));
        std::cout << "Новый оклад " << employee.name() << ": " << formatNumber(employee.salary()) << "\n";
    }

    void showShifts() {
        std::cout << "\nСмены:\n";
        for (std::size_t index = 0; index < shifts_.size(); ++index) {
            const Shift& shift = *shifts_[index];
            std::cout << "  " << (index + 1) << ". " << shift.title()
                      << " | " << shift.startHour() << ":00—" << shift.endHour() << ":00"
                      << " | длительность " << shift.duration() << " ч\n";
        }
    }

    void addShift() {
        const std::string title = askText("Название смены");
        const int start = askInt("Час начала (0..23)");
        const int end = askInt("Час окончания (1..24)");
        auto shift = std::make_unique<Shift>(title, start, end);
        schedule_.addShift(*shift);
        shifts_.push_back(std::move(shift));
        std::cout << "Добавлена смена: " << title << " (" << start << ":00—" << end << ":00)\n";
    }

    void scheduleEmployee() {
        const Employee& employee = findEmployee(askInt("ID сотрудника"));
        showShifts();
        Shift& shift = shiftAt(askIndex("Номер смены", static_cast<int>(shifts_.size())));
        schedule_.scheduleEmployee(employee, shift);
        std::cout << "Сотрудник " << employee.name() << " назначен на смену «" << shift.title() << "»\n";
    }

    void showEmployeeHours() {
        const Employee& employee = findEmployee(askInt("ID сотрудника"));
        std::cout << "Сотрудник " << employee.name() << ": часов в графике — "
                  << schedule_.hoursFor(employee) << "\n";
    }

    void accessCardsMenu() {
        while (true) {
            std::cout << "\n--- Пропуска ---\n"
                      << "1. Показать пропуска\n"
                      << "2. Выдать пропуск сотруднику\n"
                      << "3. Разрешить зону\n"
                      << "4. Заблокировать пропуск\n"
                      << "5. Проверить проход в зону\n"
                      << "0. Назад\n";
            try {
                switch (askInt("Действие")) {
                    case 0: return;
                    case 1: showCards(); break;
                    case 2: issueCard(); break;
                    case 3: grantCardZone(); break;
                    case 4: blockCard(); break;
                    case 5: checkCardEntry(); break;
                    default: std::cout << "Неизвестный пункт меню.\n";
                }
            } catch (const FactoryException& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            }
        }
    }

    void showCards() {
        if (cards_.empty()) {
            std::cout << "Пропусков нет.\n";
            return;
        }
        std::cout << "\nПропуска:\n";
        for (std::size_t index = 0; index < cards_.size(); ++index) {
            const CardEntry& entry = cards_[index];
            std::cout << "  " << (index + 1) << ". " << entry.owner
                      << " | " << (entry.blocked ? "заблокирован" : "активен") << "\n";
        }
    }

    void issueCard() {
        Employee& employee = findEmployee(askInt("ID сотрудника"));
        cards_.push_back(CardEntry{std::make_unique<AccessCard>(employee), employee.name(), false});
        std::cout << "Выдан пропуск №" << cards_.size() << " сотруднику " << employee.name() << "\n";
    }

    void grantCardZone() {
        showCards();
        if (cards_.empty()) return;
        CardEntry& entry = cardAt(askIndex("Номер пропуска", static_cast<int>(cards_.size())));
        const std::string zone = askText("Зона");
        entry.card->grant(zone);
        std::cout << "Зона «" << zone << "» разрешена для " << entry.owner << "\n";
    }

    void blockCard() {
        showCards();
        if (cards_.empty()) return;
        CardEntry& entry = cardAt(askIndex("Номер пропуска", static_cast<int>(cards_.size())));
        entry.card->block();
        entry.blocked = true;
        std::cout << "Пропуск " << entry.owner << " заблокирован\n";
    }

    void checkCardEntry() {
        showCards();
        if (cards_.empty()) return;
        const CardEntry& entry = cardAt(askIndex("Номер пропуска", static_cast<int>(cards_.size())));
        const std::string zone = askText("Зона для прохода");
        entry.card->enter(zone);
        std::cout << "Доступ разрешён: " << entry.owner << " → «" << zone << "»\n";
    }

    void warehouseMenu() {
        while (true) {
            std::cout << "\n--- Склады, материалы и инвентаризация ---\n"
                      << " 1. Показать остатки на складах\n"
                      << " 2. Показать материалы\n"
                      << " 3. Изменить цену материала\n"
                      << " 4. Положить материал на склад\n"
                      << " 5. Списать материал со склада\n"
                      << " 6. Переместить материал между складами\n"
                      << " 7. Проверить правило пополнения\n"
                      << " 8. Новая инвентаризация\n"
                      << " 9. Внести пересчёт в акт\n"
                      << "10. Показать расхождения\n"
                      << "11. Подписать акт\n"
                      << "12. Проверить актуальность акта\n"
                      << " 0. Назад\n";
            try {
                switch (askInt("Действие")) {
                    case 0: return;
                    case 1: showWarehouseStock(); break;
                    case 2: showMaterials(); break;
                    case 3: repriceMaterial(); break;
                    case 4: storeMaterial(); break;
                    case 5: withdrawMaterial(); break;
                    case 6: transferMaterial(); break;
                    case 7: checkReorderRule(); break;
                    case 8: createAudit(); break;
                    case 9: recordAuditCount(); break;
                    case 10: showAuditDiscrepancies(); break;
                    case 11: signAudit(); break;
                    case 12: checkAuditAge(); break;
                    default: std::cout << "Неизвестный пункт меню.\n";
                }
            } catch (const FactoryException& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            }
        }
    }

    void showWarehouseStock() {
        const Warehouse* warehouses[] = {&raw_, &ready_};
        for (const Warehouse* warehouse : warehouses) {
            std::cout << "\nСклад «" << warehouse->name() << "»:\n";
            for (const auto& material : materials_) {
                std::cout << "  " << material->code() << " | " << material->title()
                          << " | " << warehouse->stockOf(material->code()) << "\n";
            }
            for (const auto& product : products_) {
                std::cout << "  " << product->sku() << " | " << product->title()
                          << " | " << warehouse->stockOf(product->sku()) << "\n";
            }
        }
    }

    void showMaterials() {
        std::cout << "\nМатериалы:\n";
        for (std::size_t index = 0; index < materials_.size(); ++index) {
            const Material& material = *materials_[index];
            std::cout << "  " << (index + 1) << ". " << material.code() << " | " << material.title()
                      << " | цена за ед.: " << formatNumber(material.costOf(1))
                      << " | вес за ед.: " << formatNumber(material.weightOf(1), 2) << "\n";
        }
    }

    void repriceMaterial() {
        Material& material = materialAt(askIndex("Номер материала", static_cast<int>(materials_.size())));
        material.reprice(askNumber("Новая цена за единицу"));
        std::cout << "Новая цена " << material.title() << ": " << formatNumber(material.costOf(1)) << "\n";
    }

    void storeMaterial() {
        Warehouse& warehouse = chooseWarehouse("На какой склад положить");
        const Material& material = materialAt(askIndex("Номер материала", static_cast<int>(materials_.size())));
        warehouse.store(material.code(), askInt("Количество"));
        std::cout << "На складе «" << warehouse.name() << "» теперь " << warehouse.stockOf(material.code())
                  << " ед. " << material.title() << "\n";
    }

    void withdrawMaterial() {
        Warehouse& warehouse = chooseWarehouse("С какого склада списать");
        const Material& material = materialAt(askIndex("Номер материала", static_cast<int>(materials_.size())));
        warehouse.withdraw(material.code(), askInt("Количество"));
        std::cout << "На складе «" << warehouse.name() << "» осталось " << warehouse.stockOf(material.code())
                  << " ед. " << material.title() << "\n";
    }

    void transferMaterial() {
        const Material& material = materialAt(askIndex("Номер материала", static_cast<int>(materials_.size())));
        const int quantity = askInt("Количество");
        const int direction = askInt("Направление (1 — сырьё → готовая продукция, 2 — обратно)");
        if (direction == 1) {
            raw_.transferTo(ready_, material.code(), quantity);
        } else if (direction == 2) {
            ready_.transferTo(raw_, material.code(), quantity);
        } else {
            throw InvalidDataException("неверное направление перемещения");
        }
        std::cout << "Перемещено " << quantity << " ед. " << material.title()
                  << " | сырьё: " << raw_.stockOf(material.code())
                  << ", готовая продукция: " << ready_.stockOf(material.code()) << "\n";
    }

    void checkReorderRule() {
        const Material& material = materialAt(askIndex("Номер материала", static_cast<int>(materials_.size())));
        const int minimum = askInt("Минимальный остаток");
        const int batch = askInt("Размер партии заказа");
        const Warehouse& warehouse = chooseWarehouse("Проверяемый склад");
        const ReorderRule rule(material, minimum, batch);
        const int quantity = rule.quantityToOrder(warehouse);
        std::cout << "Остаток " << material.title() << ": " << warehouse.stockOf(material.code())
                  << " | нужно заказать: " << quantity << "\n";
        center_.checkStock(rule, warehouse);
        std::cout << "Проверка выполнена; при нехватке создано уведомление.\n";
    }

    void createAudit() {
        const int year = askInt("Год инвентаризации");
        audit_ = std::make_unique<InventoryAudit>(year);
        std::cout << "Создан акт инвентаризации за " << year << " год. Внесите пересчёт по материалам.\n";
    }

    void recordAuditCount() {
        if (!audit_) throw InvalidOrderStateException("сначала создайте инвентаризацию");
        const Material& material = materialAt(askIndex("Номер материала", static_cast<int>(materials_.size())));
        const int quantity = askInt("Пересчитанное количество");
        if (quantity < 0) throw InvalidDataException("количество не может быть отрицательным");
        audit_->recordCount(material, quantity);
        std::cout << "В акт записано: " << material.title() << " — " << quantity << "\n";
    }

    void showAuditDiscrepancies() {
        if (!audit_) throw InvalidOrderStateException("сначала создайте инвентаризацию");
        std::cout << "\nРасхождения по складу «" << raw_.name() << "»:\n";
        for (const auto& material : materials_) {
            try {
                const int difference = audit_->discrepancy(raw_, *material);
                std::cout << "  " << material->code() << " | " << material->title()
                          << " | факт: " << raw_.stockOf(material->code())
                          << " | расхождение: " << difference << "\n";
            } catch (const ItemNotFoundException&) {
                std::cout << "  " << material->code() << " | " << material->title()
                          << " | не пересчитано\n";
            }
        }
    }

    void signAudit() {
        if (!audit_) throw InvalidOrderStateException("сначала создайте инвентаризацию");
        const std::string auditor = askText("ФИО подписанта");
        audit_->sign(auditor);
        std::cout << "Акт подписан: " << auditor << "\n";
    }

    void checkAuditAge() {
        if (!audit_) throw InvalidOrderStateException("сначала создайте инвентаризацию");
        std::cout << "Акт " << (audit_->isOutdated(currentYear_) ? "устарел" : "актуален")
                  << " для " << currentYear_ << " года\n";
    }

    void equipmentMenu() {
        while (true) {
            std::cout << "\n--- Оборудование, ремонт и простои ---\n"
                      << " 1. Показать станки\n"
                      << " 2. Добавить датчик к станку\n"
                      << " 3. Выполнить работу на станке\n"
                      << " 4. Сломать станок\n"
                      << " 5. Восстановить станок\n"
                      << " 6. Показать запчасти\n"
                      << " 7. Пополнить запчасть\n"
                      << " 8. Использовать запчасть\n"
                      << " 9. Показать заявки на ремонт\n"
                      << "10. Создать заявку на ремонт\n"
                      << "11. Назначить инженера на заявку\n"
                      << "12. Использовать запчасть в заявке\n"
                      << "13. Закрыть заявку\n"
                      << "14. Учесть простой станка\n"
                      << "15. Показать доступность станка\n"
                      << "16. Увеличить возраст станков на год\n"
                      << " 0. Назад\n";
            try {
                switch (askInt("Действие")) {
                    case 0: return;
                    case 1: showMachines(); break;
                    case 2: addSensorToMachine(); break;
                    case 3: operateMachine(); break;
                    case 4: breakDownMachine(); break;
                    case 5: restoreMachine(); break;
                    case 6: showSpareParts(); break;
                    case 7: replenishSparePart(); break;
                    case 8: consumeSparePart(); break;
                    case 9: showTickets(); break;
                    case 10: createTicket(); break;
                    case 11: assignTicketEngineer(); break;
                    case 12: useTicketPart(); break;
                    case 13: closeTicket(); break;
                    case 14: recordDowntime(); break;
                    case 15: showMachineAvailability(); break;
                    case 16: ageMachines(); break;
                    default: std::cout << "Неизвестный пункт меню.\n";
                }
            } catch (const FactoryException& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            }
        }
    }

    void showMachines() {
        std::cout << "\nСтанки:\n";
        for (std::size_t index = 0; index < machines_.size(); ++index) {
            const Machine& machine = *machines_[index];
            const CncMachine* cnc = dynamic_cast<const CncMachine*>(&machine);
            const IndustrialRobot* robot = dynamic_cast<const IndustrialRobot*>(&machine);
            std::string kind = "станок";
            if (cnc != nullptr) kind = "станок с ЧПУ";
            else if (robot != nullptr) kind = "промышленный робот";
            std::cout << "  " << (index + 1) << ". " << machine.serial()
                      << " | " << kind
                      << " | " << machine.unitsPerHour() << " ед./ч"
                      << " | остаточная стоимость " << formatNumber(machine.depreciatedValue())
                      << " | критические показания: " << (machine.hasCriticalReadings() ? "да" : "нет");
            if (cnc != nullptr) {
                std::cout << " | программа готова: " << (cnc->isReady() ? "да" : "нет");
            }
            std::cout << "\n";
        }
    }

    void addSensorToMachine() {
        Machine& machine = machineAt(askIndex("Номер станка", static_cast<int>(machines_.size())));
        const std::string type = askText("Тип датчика");
        const double limit = askNumber("Предельное значение");
        if (limit <= 0) throw InvalidDataException("предел датчика должен быть положительным");
        const double value = askNumber("Текущее показание");
        Sensor sensor(type, limit);
        sensor.read(value);
        const bool critical = sensor.isCritical();
        const double load = sensor.loadPercent();
        sensor.registerAlarm();
        machine.attachSensor(sensor);
        std::cout << "Датчик «" << type << "» подключён к " << machine.serial()
                  << " | нагрузка " << formatNumber(load, 1) << "%"
                  << " | " << (critical ? "КРИТИЧЕСКОЕ ЗНАЧЕНИЕ" : "норма") << "\n";
    }

    void operateMachine() {
        Machine& machine = machineAt(askIndex("Номер станка", static_cast<int>(machines_.size())));
        const Worker& worker = workerById(askInt("ID рабочего"));
        const int hours = askInt("Часов работы");
        if (hours <= 0) throw InvalidDataException("число часов должно быть положительным");
        machine.operate(worker, hours, currentYear_);
        std::cout << machine.serial() << " отработал " << hours << " ч под управлением "
                  << worker.name() << "\n";
    }

    void breakDownMachine() {
        Machine& machine = machineAt(askIndex("Номер станка", static_cast<int>(machines_.size())));
        machine.breakDown();
        std::cout << "Станок " << machine.serial() << " сломан\n";
    }

    void restoreMachine() {
        Machine& machine = machineAt(askIndex("Номер станка", static_cast<int>(machines_.size())));
        machine.restore();
        std::cout << "Станок " << machine.serial() << " восстановлен, счётчик обслуживания сброшен\n";
    }

    void showSpareParts() {
        std::cout << "\nЗапасные части:\n";
        for (std::size_t index = 0; index < spareParts_.size(); ++index) {
            const SparePart& part = *spareParts_[index];
            std::cout << "  " << (index + 1) << ". " << part.partNumber()
                      << " | остаток: " << part.stock()
                      << " | цена: " << formatNumber(part.price())
                      << (part.needsRestock() ? " | ПОРА ПОПОЛНИТЬ" : "") << "\n";
        }
    }

    void replenishSparePart() {
        showSpareParts();
        SparePart& part = sparePartAt(askIndex("Номер запчасти", static_cast<int>(spareParts_.size())));
        const int quantity = askInt("Сколько добавить");
        if (quantity <= 0) throw InvalidDataException("количество должно быть положительным");
        part.replenish(quantity);
        std::cout << "Остаток " << part.partNumber() << ": " << part.stock() << "\n";
    }

    void consumeSparePart() {
        showSpareParts();
        SparePart& part = sparePartAt(askIndex("Номер запчасти", static_cast<int>(spareParts_.size())));
        const int quantity = askInt("Сколько списать");
        if (quantity <= 0) throw InvalidDataException("количество должно быть положительным");
        const double cost = part.consume(quantity);
        std::cout << "Списано " << quantity << " шт. " << part.partNumber()
                  << " на сумму " << formatNumber(cost)
                  << ", остаток: " << part.stock() << "\n";
    }

    void showTickets() {
        if (tickets_.empty()) {
            std::cout << "Заявок на ремонт нет.\n";
            return;
        }
        std::cout << "\nЗаявки на ремонт:\n";
        for (std::size_t index = 0; index < tickets_.size(); ++index) {
            const TicketEntry& entry = tickets_[index];
            const Machine& machine = machineAt(entry.machineNumber);
            std::cout << "  " << (index + 1) << ". " << machine.serial()
                      << " | " << entry.issue
                      << " | " << (entry.closed ? "закрыта" : "открыта");
            if (entry.closed) std::cout << " | стоимость " << formatNumber(entry.cost);
            std::cout << "\n";
        }
    }

    void createTicket() {
        const int machineNumber = askIndex("Номер станка", static_cast<int>(machines_.size()));
        Machine& machine = machineAt(machineNumber);
        const std::string issue = askText("Описание неисправности");
        auto ticket = std::make_unique<MaintenanceTicket>(machine);
        ticket->describeIssue(issue);
        tickets_.push_back(TicketEntry{std::move(ticket), machineNumber, issue, false, 0});
        std::cout << "Создана заявка №" << tickets_.size() << " на " << machine.serial() << "\n";
    }

    void assignTicketEngineer() {
        showTickets();
        if (tickets_.empty()) return;
        const int number = askIndex("Номер заявки", static_cast<int>(tickets_.size()));
        TicketEntry& entry = ticketAt(number);
        Engineer& engineer = engineerById(askInt("ID инженера"));
        entry.ticket->assignEngineer(engineer);
        std::cout << "Заявка №" << number << " назначена инженеру "
                  << engineer.name() << "\n";
    }

    void useTicketPart() {
        showTickets();
        if (tickets_.empty()) return;
        TicketEntry& entry = ticketAt(askIndex("Номер заявки", static_cast<int>(tickets_.size())));
        showSpareParts();
        SparePart& part = sparePartAt(askIndex("Номер запчасти", static_cast<int>(spareParts_.size())));
        const int quantity = askInt("Количество");
        if (quantity <= 0) throw InvalidDataException("количество должно быть положительным");
        entry.ticket->usePart(part, quantity);
        std::cout << "Запчасть " << part.partNumber() << " списана в заявку, остаток: "
                  << part.stock() << "\n";
    }

    void closeTicket() {
        showTickets();
        if (tickets_.empty()) return;
        TicketEntry& entry = ticketAt(askIndex("Номер заявки", static_cast<int>(tickets_.size())));
        const double cost = entry.ticket->close();
        entry.closed = true;
        entry.cost = cost;
        std::cout << "Заявка закрыта. Стоимость ремонта: " << formatNumber(cost) << "\n";
    }

    void recordDowntime() {
        const Machine& machine = machineAt(askIndex("Номер станка", static_cast<int>(machines_.size())));
        const int hours = askInt("Часов простоя");
        downtime_.record(machine, hours);
        std::cout << "Простой учтён. Всего простоев " << machine.serial() << ": "
                  << downtime_.totalFor(machine) << " ч\n";
    }

    void showMachineAvailability() {
        const Machine& machine = machineAt(askIndex("Номер станка", static_cast<int>(machines_.size())));
        const int plannedHours = askInt("Плановый фонд часов");
        if (plannedHours <= 0) throw InvalidDataException("плановый фонд часов должен быть положительным");
        std::cout << "Доступность " << machine.serial() << ": "
                  << formatNumber(downtime_.availability(machine, plannedHours), 1)
                  << "% (простой " << downtime_.totalFor(machine) << " ч из "
                  << plannedHours << " ч)\n";
    }

    void ageMachines() {
        for (const auto& machine : machines_) machine->passYear();
        std::cout << "Возраст всех станков увеличен на 1 год.\n";
        showMachines();
    }

    void productionMenu() {
        while (true) {
            std::cout << "\n--- Производство ---\n"
                      << " 1. Показать линии\n"
                      << " 2. Создать линию\n"
                      << " 3. Установить станок на линию\n"
                      << " 4. Запустить линию\n"
                      << " 5. Остановить линию\n"
                      << " 6. Показать спецификации\n"
                      << " 7. Создать спецификацию\n"
                      << " 8. Добавить строку в спецификацию\n"
                      << " 9. Показать производственные заказы\n"
                      << "10. Создать производственный заказ\n"
                      << "11. Запустить заказ\n"
                      << "12. Произвести по заказу\n"
                      << "13. Показать партии\n"
                      << "14. Показать производственный план\n"
                      << "15. Показать цех\n"
                      << "16. Аварийная остановка цеха\n"
                      << " 0. Назад\n";
            try {
                switch (askInt("Действие")) {
                    case 0: return;
                    case 1: showLines(); break;
                    case 2: createLine(); break;
                    case 3: installMachineOnLine(); break;
                    case 4: startLine(); break;
                    case 5: stopLine(); break;
                    case 6: showBoms(); break;
                    case 7: createBom(); break;
                    case 8: addBomLine(); break;
                    case 9: showOrders(); break;
                    case 10: createOrder(); break;
                    case 11: launchOrder(); break;
                    case 12: produceOrder(); break;
                    case 13: showBatches(); break;
                    case 14: showPlan(); break;
                    case 15: showWorkshop(); break;
                    case 16: evacuateWorkshop(); break;
                    default: std::cout << "Неизвестный пункт меню.\n";
                }
            } catch (const FactoryException& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            }
        }
    }

    void showLines() {
        std::cout << "\nПроизводственные линии:\n";
        for (std::size_t index = 0; index < lines_.size(); ++index) {
            const ProductionLine& line = *lines_[index];
            std::cout << "  " << (index + 1) << ". " << line.name()
                      << " | " << (line.isRunning() ? "работает" : "остановлена")
                      << " | производительность " << line.throughput() << " ед./ч\n";
        }
    }

    void createLine() {
        const std::string name = askText("Название линии");
        lines_.push_back(std::make_unique<ProductionLine>(name));
        std::cout << "Создана линия «" << name << "»\n";
    }

    void installMachineOnLine() {
        ProductionLine& line = lineAt(askIndex("Номер линии", static_cast<int>(lines_.size())));
        showMachines();
        Machine& machine = machineAt(askIndex("Номер станка", static_cast<int>(machines_.size())));
        line.install(machine);
        std::cout << "Станок " << machine.serial() << " установлен на линию «" << line.name()
                  << "»; производительность " << line.throughput() << " ед./ч\n";
    }

    void startLine() {
        ProductionLine& line = lineAt(askIndex("Номер линии", static_cast<int>(lines_.size())));
        line.start();
        std::cout << "Линия «" << line.name() << "» запущена\n";
    }

    void stopLine() {
        ProductionLine& line = lineAt(askIndex("Номер линии", static_cast<int>(lines_.size())));
        line.emergencyStop();
        std::cout << "Линия «" << line.name() << "» остановлена\n";
    }

    void showBoms() {
        std::cout << "\nСпецификации:\n";
        for (std::size_t index = 0; index < boms_.size(); ++index) {
            const BillOfMaterials& bom = *boms_[index];
            std::cout << "  " << (index + 1) << ". " << bom.product().title()
                      << " (" << bom.product().sku() << ")"
                      << " | себестоимость материалов: " << formatNumber(bom.unitCost()) << "\n";
        }
    }

    void createBom() {
        showProducts();
        Product& product = productAt(askIndex("Номер изделия", static_cast<int>(products_.size())));
        boms_.push_back(std::make_unique<BillOfMaterials>(product));
        std::cout << "Создана спецификация изделия «" << product.title() << "»\n";
    }

    void showProducts() {
        std::cout << "\nИзделия:\n";
        for (std::size_t index = 0; index < products_.size(); ++index) {
            const Product& product = *products_[index];
            std::cout << "  " << (index + 1) << ". " << product.sku() << " | " << product.title()
                      << " | цена за 1: " << formatNumber(product.priceFor(1))
                      << " | цена за 100: " << formatNumber(product.priceFor(100)) << "\n";
        }
    }

    void addBomLine() {
        showBoms();
        BillOfMaterials& bom = bomAt(askIndex("Номер спецификации", static_cast<int>(boms_.size())));
        showMaterials();
        const Material& material = materialAt(askIndex("Номер материала", static_cast<int>(materials_.size())));
        const int perUnit = askInt("Количество на единицу изделия");
        if (perUnit <= 0) throw InvalidDataException("количество на единицу должно быть положительным");
        bom.addLine(BomLine(material, perUnit));
        std::cout << "Строка добавлена. Себестоимость материалов: " << formatNumber(bom.unitCost()) << "\n";
    }

    void showOrders() {
        if (orders_.empty()) {
            std::cout << "Производственных заказов нет.\n";
            return;
        }
        std::cout << "\nПроизводственные заказы:\n";
        for (std::size_t index = 0; index < orders_.size(); ++index) {
            const OrderEntry& entry = orders_[index];
            const ProductionOrder& order = *entry.order;
            std::cout << "  " << (index + 1) << ". спецификация №" << entry.bomNumber
                      << " | план " << order.planned()
                      << " | выпущено " << order.produced()
                      << " | готовность " << formatNumber(order.progress(), 1) << "%"
                      << " | " << (entry.launched ? "запущен" : "не запущен") << "\n";
        }
    }

    void createOrder() {
        showBoms();
        const int bomNumber = askIndex("Номер спецификации", static_cast<int>(boms_.size()));
        const int planned = askInt("Плановый выпуск");
        auto order = std::make_unique<ProductionOrder>(bomAt(bomNumber), planned);
        plan_.include(*order);
        orders_.push_back(OrderEntry{std::move(order), bomNumber, false});
        std::cout << "Создан производственный заказ №" << orders_.size() << "\n";
    }

    void launchOrder() {
        showOrders();
        if (orders_.empty()) return;
        OrderEntry& entry = orderAt(askIndex("Номер заказа", static_cast<int>(orders_.size())));
        Warehouse& warehouse = chooseWarehouse("С какого склада списать материалы");
        entry.order->launch(warehouse);
        entry.launched = true;
        std::cout << "Заказ запущен, материалы списаны со склада «" << warehouse.name() << "»\n";
    }

    void produceOrder() {
        showOrders();
        if (orders_.empty()) return;
        OrderEntry& entry = orderAt(askIndex("Номер заказа", static_cast<int>(orders_.size())));
        showLines();
        ProductionLine& line = lineAt(askIndex("Номер линии", static_cast<int>(lines_.size())));
        Worker& worker = workerById(askInt("ID рабочего"));
        auto batch = std::make_unique<ProductBatch>(entry.order->produce(line, worker, currentYear_));
        batches_.push_back(BatchEntry{std::move(batch), false, false});
        std::cout << "Произведена партия №" << batches_.size() << ": "
                  << batches_.back().batch->product().title()
                  << ", годных единиц: " << batches_.back().batch->goodUnits()
                  << ", готовность заказа: " << formatNumber(entry.order->progress(), 1) << "%\n";
    }

    void showBatches() {
        if (batches_.empty()) {
            std::cout << "Партий продукции нет.\n";
            return;
        }
        std::cout << "\nПартии продукции:\n";
        for (std::size_t index = 0; index < batches_.size(); ++index) {
            const BatchEntry& entry = batches_[index];
            const ProductBatch& batch = *entry.batch;
            std::cout << "  " << (index + 1) << ". " << batch.product().title()
                      << " | размер " << batch.size()
                      << " | брак " << batch.defects()
                      << " | годных " << batch.goodUnits()
                      << " | доля брака " << formatNumber(batch.defectRate() * 100, 2) << "%"
                      << " | проверена: " << (entry.approved ? "да" : "нет")
                      << " | отгружена: " << (entry.shipped ? "да" : "нет") << "\n";
        }
    }

    void showPlan() {
        std::cout << "Выполнение производственного плана: "
                  << formatNumber(plan_.completion(), 1) << "% | "
                  << (plan_.isFulfilled() ? "план выполнен" : "план не выполнен") << "\n";
    }

    void showWorkshop() {
        std::cout << "Цех: часовая мощность " << workshop_.hourlyCapacity()
                  << " ед./ч | на м²: " << formatNumber(workshop_.capacityPerSquareMeter(), 4)
                  << " | истощённых рабочих: " << workshop_.exhaustedCount() << "\n";
    }

    void evacuateWorkshop() {
        workshop_.evacuate();
        std::cout << "Цех эвакуирован, все производственные линии остановлены.\n";
    }

    void qualityMenu() {
        while (true) {
            std::cout << "\n--- Качество и лаборатория ---\n"
                      << " 1. Показать стандарты\n"
                      << " 2. Создать стандарт\n"
                      << " 3. Ужесточить стандарт\n"
                      << " 4. Опубликовать новую редакцию стандарта\n"
                      << " 5. Показать партии\n"
                      << " 6. Провести контроль партии\n"
                      << " 7. Доработать брак в партии\n"
                      << " 8. Отгрузить партию на склад\n"
                      << " 9. Показать отчёты о дефектах\n"
                      << "10. Создать отчёт о дефекте\n"
                      << "11. Эскалировать дефект\n"
                      << "12. Назначить инженера на дефект\n"
                      << "13. Решить дефект\n"
                      << "14. Лабораторные испытания\n"
                      << " 0. Назад\n";
            try {
                switch (askInt("Действие")) {
                    case 0: return;
                    case 1: showStandards(); break;
                    case 2: createStandard(); break;
                    case 3: tightenStandard(); break;
                    case 4: publishStandardRevision(); break;
                    case 5: showBatches(); break;
                    case 6: inspectBatch(); break;
                    case 7: reworkBatch(); break;
                    case 8: shipBatch(); break;
                    case 9: showDefects(); break;
                    case 10: createDefect(); break;
                    case 11: escalateDefect(); break;
                    case 12: assignDefect(); break;
                    case 13: resolveDefect(); break;
                    case 14: labTestsMenu(); break;
                    default: std::cout << "Неизвестный пункт меню.\n";
                }
            } catch (const FactoryException& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            }
        }
    }

    void showStandards() {
        std::cout << "\nСтандарты качества:\n";
        for (std::size_t index = 0; index < standards_.size(); ++index) {
            std::cout << "  " << (index + 1) << ". " << standards_[index]->code() << "\n";
        }
    }

    void createStandard() {
        const std::string code = askText("Код стандарта");
        const double maxRate = askNumber("Максимальная доля брака (0..1)");
        if (maxRate < 0 || maxRate > 1) throw InvalidDataException("доля брака должна быть от 0 до 1");
        standards_.push_back(std::make_unique<QualityStandard>(code, maxRate));
        std::cout << "Создан стандарт " << code << "\n";
    }

    void tightenStandard() {
        showStandards();
        QualityStandard& standard = standardAt(askIndex("Номер стандарта", static_cast<int>(standards_.size())));
        standard.tighten(askNumber("Коэффициент ужесточения (0..1)"));
        std::cout << "Стандарт " << standard.code() << " ужесточён\n";
    }

    void publishStandardRevision() {
        showStandards();
        QualityStandard& standard = standardAt(askIndex("Номер стандарта", static_cast<int>(standards_.size())));
        standard.publishRevision(askNumber("Новая допустимая доля брака (0..1)"));
        std::cout << "Опубликована новая редакция стандарта " << standard.code() << "\n";
    }

    void inspectBatch() {
        showBatches();
        if (batches_.empty()) return;
        BatchEntry& entry = batchAt(askIndex("Номер партии", static_cast<int>(batches_.size())));
        showStandards();
        const QualityStandard& standard = standardAt(askIndex("Номер стандарта", static_cast<int>(standards_.size())));
        const int foundDefects = askInt("Найдено дефектов");
        inspector_->inspect(*entry.batch, standard, foundDefects);
        entry.approved = true;
        std::cout << "Партия прошла контроль по стандарту " << standard.code()
                  << " (всего проверок: " << inspector_->inspectionCount() << ")\n";
    }

    void reworkBatch() {
        showBatches();
        if (batches_.empty()) return;
        BatchEntry& entry = batchAt(askIndex("Номер партии", static_cast<int>(batches_.size())));
        entry.batch->rework(askInt("Сколько дефектных единиц доработать"));
        std::cout << "Осталось брака: " << entry.batch->defects()
                  << ", годных: " << entry.batch->goodUnits() << "\n";
    }

    void shipBatch() {
        showBatches();
        if (batches_.empty()) return;
        BatchEntry& entry = batchAt(askIndex("Номер партии", static_cast<int>(batches_.size())));
        Warehouse& warehouse = chooseWarehouse("На какой склад отгрузить");
        entry.batch->ship(warehouse);
        entry.shipped = true;
        entry.approved = false;
        std::cout << "Партия отгружена на склад «" << warehouse.name() << "»; остаток "
                  << entry.batch->product().title() << ": "
                  << warehouse.stockOf(entry.batch->product().sku()) << "\n";
    }

    void showDefects() {
        if (defects_.empty()) {
            std::cout << "Отчётов о дефектах нет.\n";
            return;
        }
        std::cout << "\nОтчёты о дефектах:\n";
        for (std::size_t index = 0; index < defects_.size(); ++index) {
            const DefectEntry& entry = defects_[index];
            std::cout << "  " << (index + 1) << ". " << entry.description
                      << " | важность " << entry.severity
                      << " | " << (entry.resolved ? "устранён" : "открыт")
                      << (entry.report->blocksRelease() ? " | БЛОКИРУЕТ ВЫПУСК" : "");
            if (!entry.assignee.empty()) std::cout << " | исполнитель: " << entry.assignee;
            std::cout << "\n";
        }
    }

    void createDefect() {
        const std::string description = askText("Описание дефекта");
        const int severity = askInt("Важность (1..5)");
        if (severity < 1 || severity > 5) throw InvalidDataException("важность должна быть от 1 до 5");
        defects_.push_back(DefectEntry{std::make_unique<DefectReport>(description, severity),
                                       description, severity, false, ""});
        std::cout << "Создан отчёт о дефекте №" << defects_.size() << "\n";
    }

    void escalateDefect() {
        showDefects();
        if (defects_.empty()) return;
        DefectEntry& entry = defectAt(askIndex("Номер дефекта", static_cast<int>(defects_.size())));
        entry.report->escalate();
        entry.severity = std::min(5, entry.severity + 1);
        std::cout << "Дефект эскалирован, важность: " << entry.severity << "\n";
    }

    void assignDefect() {
        showDefects();
        if (defects_.empty()) return;
        DefectEntry& entry = defectAt(askIndex("Номер дефекта", static_cast<int>(defects_.size())));
        const Engineer& engineer = engineerById(askInt("ID инженера"));
        entry.report->assignTo(engineer);
        entry.assignee = engineer.name();
        std::cout << "Дефект назначен инженеру " << engineer.name() << "\n";
    }

    void resolveDefect() {
        showDefects();
        if (defects_.empty()) return;
        DefectEntry& entry = defectAt(askIndex("Номер дефекта", static_cast<int>(defects_.size())));
        entry.report->resolve();
        entry.resolved = true;
        std::cout << "Дефект «" << entry.description << "» устранён\n";
    }

    void labTestsMenu() {
        while (true) {
            std::cout << "\n--- Лабораторные испытания ---\n"
                      << "1. Показать испытания\n"
                      << "2. Создать испытание\n"
                      << "3. Добавить образец\n"
                      << "4. Отклонить выброс\n"
                      << "0. Назад\n";
            try {
                switch (askInt("Действие")) {
                    case 0: return;
                    case 1: showLabTests(); break;
                    case 2: createLabTest(); break;
                    case 3: addLabSample(); break;
                    case 4: rejectLabOutlier(); break;
                    default: std::cout << "Неизвестный пункт меню.\n";
                }
            } catch (const FactoryException& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            }
        }
    }

    void showLabTests() {
        if (labTests_.empty()) {
            std::cout << "Испытаний нет.\n";
            return;
        }
        std::cout << "\nЛабораторные испытания:\n";
        for (std::size_t index = 0; index < labTests_.size(); ++index) {
            const LabEntry& entry = labTests_[index];
            std::cout << "  " << (index + 1) << ". " << entry.name
                      << " | минимум прочности: " << formatNumber(entry.minStrength)
                      << " | среднее: ";
            try {
                std::cout << formatNumber(entry.test->average())
                          << " | " << (entry.test->passed() ? "ПРОЙДЕНО" : "НЕ ПРОЙДЕНО");
            } catch (const ItemNotFoundException&) {
                std::cout << "нет образцов";
            }
            std::cout << "\n";
        }
    }

    void createLabTest() {
        const std::string name = askText("Название испытания");
        const double minStrength = askNumber("Минимальная прочность");
        labTests_.push_back(LabEntry{name, minStrength, std::make_unique<LabTest>(minStrength)});
        std::cout << "Создано испытание №" << labTests_.size() << ": " << name << "\n";
    }

    void addLabSample() {
        showLabTests();
        if (labTests_.empty()) return;
        LabEntry& entry = labAt(askIndex("Номер испытания", static_cast<int>(labTests_.size())));
        entry.test->addSample(askNumber("Значение образца"));
        std::cout << "Образец добавлен, среднее: " << formatNumber(entry.test->average()) << "\n";
    }

    void rejectLabOutlier() {
        showLabTests();
        if (labTests_.empty()) return;
        LabEntry& entry = labAt(askIndex("Номер испытания", static_cast<int>(labTests_.size())));
        const bool rejected = entry.test->rejectOutlier(askNumber("Значение для проверки"));
        std::cout << (rejected ? "Выброс отклонён" : "Значение принято как образец") << "\n";
    }

    void commerceMenu() {
        while (true) {
            std::cout << "\n--- Закупки, продажи и доставка ---\n"
                      << " 1. Показать поставщиков\n"
                      << " 2. Оценить поставщика\n"
                      << " 3. Отметить опоздание поставщика\n"
                      << " 4. Показать материалы и цены\n"
                      << " 5. Показать заказы на закупку\n"
                      << " 6. Создать заказ на закупку\n"
                      << " 7. Оплатить закупку\n"
                      << " 8. Принять закупку на склад\n"
                      << " 9. Показать клиентов\n"
                      << "10. Показать заказы клиентов\n"
                      << "11. Создать заказ клиента\n"
                      << "12. Добавить позицию в заказ клиента\n"
                      << "13. Выставить счёт по заказу\n"
                      << "14. Оплатить счёт заказа\n"
                      << "15. Отгрузить заказ клиенту\n"
                      << "16. Доставка\n"
                      << " 0. Назад\n";
            try {
                switch (askInt("Действие")) {
                    case 0: return;
                    case 1: showSuppliers(); break;
                    case 2: rateSupplier(); break;
                    case 3: delaySupplier(); break;
                    case 4: showMaterials(); break;
                    case 5: showPurchases(); break;
                    case 6: createPurchase(); break;
                    case 7: payPurchase(); break;
                    case 8: receivePurchase(); break;
                    case 9: showCustomers(); break;
                    case 10: showSales(); break;
                    case 11: createSale(); break;
                    case 12: addSaleItem(); break;
                    case 13: makeSaleInvoice(); break;
                    case 14: paySaleInvoice(); break;
                    case 15: fulfilSale(); break;
                    case 16: deliveryMenu(); break;
                    default: std::cout << "Неизвестный пункт меню.\n";
                }
            } catch (const FactoryException& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            }
        }
    }

    void showSuppliers() {
        std::cout << "\nПоставщики:\n";
        for (std::size_t index = 0; index < suppliers_.size(); ++index) {
            const SupplierEntry& entry = suppliers_[index];
            const Supplier& supplier = *entry.supplier;
            std::cout << "  " << (index + 1) << ". " << supplier.name()
                      << " | рейтинг " << formatNumber(supplier.rating(), 2)
                      << " | опозданий " << supplier.lateDeliveries()
                      << " | " << (supplier.isReliable() ? "надёжен" : "ненадёжен")
                      << " | счёт: " << formatNumber(accountAt(entry.accountNumber).balance()) << "\n";
        }
    }

    void rateSupplier() {
        showSuppliers();
        Supplier& supplier = supplierAt(askIndex("Номер поставщика", static_cast<int>(suppliers_.size())));
        supplier.rate(askNumber("Оценка (0..5)"));
        std::cout << "Рейтинг " << supplier.name() << ": "
                  << formatNumber(supplier.rating(), 2) << "\n";
    }

    void delaySupplier() {
        showSuppliers();
        Supplier& supplier = supplierAt(askIndex("Номер поставщика", static_cast<int>(suppliers_.size())));
        supplier.registerDelay();
        std::cout << "Опоздание зарегистрировано. Рейтинг " << supplier.name() << ": "
                  << formatNumber(supplier.rating(), 2) << "\n";
    }

    void showPurchases() {
        if (purchases_.empty()) {
            std::cout << "Заказов на закупку нет.\n";
            return;
        }
        std::cout << "\nЗаказы на закупку:\n";
        for (std::size_t index = 0; index < purchases_.size(); ++index) {
            const PurchaseEntry& entry = purchases_[index];
            const Supplier& supplier = supplierAt(entry.supplierNumber);
            const Material& material = materialAt(entry.materialNumber);
            std::cout << "  " << (index + 1) << ". " << supplier.name()
                      << " | " << material.title() << " × " << entry.quantity
                      << " | сумма " << formatNumber(entry.order->total())
                      << " | " << (entry.paid ? "оплачен" : "не оплачен")
                      << " | " << (entry.received ? "принят" : "не принят") << "\n";
        }
    }

    void createPurchase() {
        showSuppliers();
        const int supplierNumber = askIndex("Номер поставщика", static_cast<int>(suppliers_.size()));
        showMaterials();
        const int materialNumber = askIndex("Номер материала", static_cast<int>(materials_.size()));
        const int quantity = askInt("Количество");
        if (quantity <= 0) throw InvalidDataException("количество должно быть положительным");
        auto order = std::make_unique<PurchaseOrder>(supplierAt(supplierNumber),
                                                     materialAt(materialNumber), quantity);
        std::cout << "Создан заказ на закупку №" << purchases_.size() + 1
                  << " на сумму " << formatNumber(order->total()) << "\n";
        purchases_.push_back(PurchaseEntry{std::move(order), supplierNumber, materialNumber,
                                           quantity, false, false});
    }

    void payPurchase() {
        showPurchases();
        if (purchases_.empty()) return;
        PurchaseEntry& entry = purchaseAt(askIndex("Номер закупки", static_cast<int>(purchases_.size())));
        const SupplierEntry& supplier = supplierAtEntry(entry.supplierNumber);
        entry.order->pay(accountAt(1));
        entry.paid = true;
        std::cout << "Закупка оплачена. Основной счёт: "
                  << formatNumber(accountAt(1).balance())
                  << ", счёт поставщика: "
                  << formatNumber(accountAt(supplier.accountNumber).balance()) << "\n";
    }

    void receivePurchase() {
        showPurchases();
        if (purchases_.empty()) return;
        PurchaseEntry& entry = purchaseAt(askIndex("Номер закупки", static_cast<int>(purchases_.size())));
        Warehouse& warehouse = chooseWarehouse("На какой склад принять");
        entry.order->receive(warehouse);
        entry.received = true;
        std::cout << "Закупка принята на склад «" << warehouse.name() << "»; остаток материала: "
                  << warehouse.stockOf(materialAt(entry.materialNumber).code()) << "\n";
    }

    void showCustomers() {
        std::cout << "\nКлиенты:\n";
        for (std::size_t index = 0; index < customers_.size(); ++index) {
            const CustomerEntry& entry = customers_[index];
            const Customer& customer = *entry.customer;
            std::cout << "  " << (index + 1) << ". " << customer.name()
                      << " | заказов " << customer.completedOrders()
                      << " | потрачено " << formatNumber(customer.totalSpent())
                      << " | скидка " << formatNumber(customer.discount() * 100, 1) << "%"
                      << (customer.isVip() ? " | VIP" : "")
                      << " | счёт: " << formatNumber(accountAt(entry.accountNumber).balance()) << "\n";
        }
    }

    void showSales() {
        if (sales_.empty()) {
            std::cout << "Заказов клиентов нет.\n";
            return;
        }
        std::cout << "\nЗаказы клиентов:\n";
        for (std::size_t index = 0; index < sales_.size(); ++index) {
            const SalesEntry& entry = sales_[index];
            std::cout << "  " << (index + 1) << ". " << customerAt(entry.customerNumber).name()
                      << " | сумма " << formatNumber(entry.order->total());
            if (entry.invoice) {
                std::cout << " | счёт " << formatNumber(entry.invoice->totalWithVat())
                          << " (" << (entry.invoice->isPaid() ? "оплачен" : "не оплачен") << ")";
            } else {
                std::cout << " | счёт не выставлен";
            }
            std::cout << " | " << (entry.fulfilled ? "отгружен" : "не отгружен") << "\n";
        }
    }

    void createSale() {
        showCustomers();
        const int customerNumber = askIndex("Номер клиента", static_cast<int>(customers_.size()));
        auto order = std::make_unique<SalesOrder>(customerAt(customerNumber));
        sales_.push_back(SalesEntry{std::move(order), customerNumber, nullptr, false});
        std::cout << "Создан заказ клиента №" << sales_.size() << "\n";
    }

    void addSaleItem() {
        showSales();
        if (sales_.empty()) return;
        SalesEntry& entry = saleAt(askIndex("Номер заказа", static_cast<int>(sales_.size())));
        if (entry.fulfilled) throw InvalidOrderStateException("заказ уже отгружен");
        showProducts();
        const Product& product = productAt(askIndex("Номер изделия", static_cast<int>(products_.size())));
        const int quantity = askInt("Количество");
        entry.order->addItem(OrderItem(product, quantity));
        std::cout << "Позиция добавлена. Сумма заказа: "
                  << formatNumber(entry.order->total()) << "\n";
    }

    void makeSaleInvoice() {
        showSales();
        if (sales_.empty()) return;
        SalesEntry& entry = saleAt(askIndex("Номер заказа", static_cast<int>(sales_.size())));
        if (entry.invoice) throw InvalidOrderStateException("счёт по заказу уже выставлен");
        const double vatPercent = askNumber("Ставка НДС, %");
        if (vatPercent < 0 || vatPercent > 100) throw InvalidDataException("ставка НДС вне диапазона 0..100");
        entry.invoice = std::make_unique<Invoice>(entry.order->makeInvoice(vatPercent / 100.0));
        std::cout << "Выставлен счёт: " << formatNumber(entry.order->total())
                  << " + НДС = " << formatNumber(entry.invoice->totalWithVat()) << "\n";
    }

    void paySaleInvoice() {
        showSales();
        if (sales_.empty()) return;
        SalesEntry& entry = saleAt(askIndex("Номер заказа", static_cast<int>(sales_.size())));
        if (!entry.invoice) throw InvalidOrderStateException("сначала выставьте счёт");
        entry.invoice->settle(customerAt(entry.customerNumber).account(), accountAt(1));
        std::cout << "Счёт оплачен. Счёт клиента: "
                  << formatNumber(customerAt(entry.customerNumber).account().balance())
                  << ", основной счёт: " << formatNumber(accountAt(1).balance()) << "\n";
    }

    void fulfilSale() {
        showSales();
        if (sales_.empty()) return;
        SalesEntry& entry = saleAt(askIndex("Номер заказа", static_cast<int>(sales_.size())));
        if (!entry.invoice) throw InvalidOrderStateException("сначала выставьте счёт");
        Warehouse& warehouse = chooseWarehouse("С какого склада отгрузить");
        entry.order->fulfil(warehouse, *entry.invoice);
        entry.fulfilled = true;
        Customer& customer = customerAt(entry.customerNumber);
        customer.addSpending(entry.invoice->totalWithVat());
        std::cout << "Заказ отгружен клиенту " << customer.name()
                  << "; заказов клиента выполнено: " << customer.completedOrders()
                  << ", всего потрачено: " << formatNumber(customer.totalSpent()) << "\n";
    }

    void deliveryMenu() {
        while (true) {
            std::cout << "\n--- Доставка ---\n"
                      << " 1. Показать грузовики\n"
                      << " 2. Загрузить материал в грузовик\n"
                      << " 3. Разгрузить грузовик\n"
                      << " 4. Завершить рейс грузовика\n"
                      << " 5. Показать рейсы\n"
                      << " 6. Создать рейс\n"
                      << " 7. Задать маршрут рейса\n"
                      << " 8. Отправить рейс\n"
                      << " 9. Завершить рейс\n"
                      << "10. Стоимость рейса\n"
                      << " 0. Назад\n";
            try {
                switch (askInt("Действие")) {
                    case 0: return;
                    case 1: showTrucks(); break;
                    case 2: loadTruck(); break;
                    case 3: unloadTruck(); break;
                    case 4: completeTruckTrip(); break;
                    case 5: showDeliveries(); break;
                    case 6: createDelivery(); break;
                    case 7: setDeliveryRoute(); break;
                    case 8: departDelivery(); break;
                    case 9: arriveDelivery(); break;
                    case 10: deliveryCost(); break;
                    default: std::cout << "Неизвестный пункт меню.\n";
                }
            } catch (const FactoryException& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            }
        }
    }

    void showTrucks() {
        std::cout << "\nГрузовики:\n";
        for (std::size_t index = 0; index < trucks_.size(); ++index) {
            const TruckEntry& entry = trucks_[index];
            std::cout << "  " << (index + 1) << ". " << entry.plate
                      << " | грузоподъёмность " << formatNumber(entry.maxLoad)
                      << " | свободно " << formatNumber(entry.truck->freeCapacity())
                      << " | рейсов " << entry.trips << "\n";
        }
    }

    void loadTruck() {
        showTrucks();
        TruckEntry& entry = truckAt(askIndex("Номер грузовика", static_cast<int>(trucks_.size())));
        showMaterials();
        const Material& material = materialAt(askIndex("Номер материала", static_cast<int>(materials_.size())));
        entry.truck->loadCargo(material, askInt("Количество единиц"));
        std::cout << "Загружено в " << entry.plate << ". Свободно: "
                  << formatNumber(entry.truck->freeCapacity()) << "\n";
    }

    void unloadTruck() {
        showTrucks();
        TruckEntry& entry = truckAt(askIndex("Номер грузовика", static_cast<int>(trucks_.size())));
        entry.truck->unload();
        std::cout << "Грузовик " << entry.plate << " разгружен\n";
    }

    void completeTruckTrip() {
        showTrucks();
        TruckEntry& entry = truckAt(askIndex("Номер грузовика", static_cast<int>(trucks_.size())));
        const bool milestone = entry.truck->completeTrip();
        ++entry.trips;
        std::cout << "Рейс грузовика " << entry.plate << " завершён; всего рейсов: " << entry.trips;
        if (milestone) std::cout << " (юбилейный 50-й рейс!)";
        std::cout << "\n";
    }

    void showDeliveries() {
        if (deliveries_.empty()) {
            std::cout << "Рейсов доставки нет.\n";
            return;
        }
        std::cout << "\nРейсы доставки:\n";
        for (std::size_t index = 0; index < deliveries_.size(); ++index) {
            const DeliveryEntry& entry = deliveries_[index];
            std::cout << "  " << (index + 1) << ". " << truckAt(entry.truckNumber).plate
                      << " | " << formatNumber(entry.distanceKm) << " км"
                      << " | маршрут: " << (entry.destination.empty() ? "не задан" : entry.destination)
                      << " | " << (entry.departed ? "в пути" : "не отправлен") << "\n";
        }
    }

    void createDelivery() {
        showTrucks();
        const int truckNumber = askIndex("Номер грузовика", static_cast<int>(trucks_.size()));
        const double distanceKm = askNumber("Расстояние, км");
        if (distanceKm <= 0) throw InvalidDataException("расстояние должно быть положительным");
        auto delivery = std::make_unique<Delivery>(*truckAt(truckNumber).truck, distanceKm);
        deliveries_.push_back(DeliveryEntry{std::move(delivery), truckNumber, distanceKm, "", false});
        std::cout << "Создан рейс доставки №" << deliveries_.size() << "\n";
    }

    void setDeliveryRoute() {
        showDeliveries();
        if (deliveries_.empty()) return;
        const int number = askIndex("Номер рейса", static_cast<int>(deliveries_.size()));
        DeliveryEntry& entry = deliveryAt(number);
        const std::string destination = askText("Пункт назначения");
        entry.delivery->route(destination);
        entry.destination = destination;
        std::cout << "Маршрут рейса №" << number << ": " << destination << "\n";
    }

    void departDelivery() {
        showDeliveries();
        if (deliveries_.empty()) return;
        DeliveryEntry& entry = deliveryAt(askIndex("Номер рейса", static_cast<int>(deliveries_.size())));
        entry.delivery->depart();
        entry.departed = true;
        std::cout << "Рейс отправлен в путь\n";
    }

    void arriveDelivery() {
        showDeliveries();
        if (deliveries_.empty()) return;
        DeliveryEntry& entry = deliveryAt(askIndex("Номер рейса", static_cast<int>(deliveries_.size())));
        entry.delivery->arrive();
        entry.departed = false;
        std::cout << "Рейс завершён, грузовик " << truckAt(entry.truckNumber).plate << " разгружен\n";
    }

    void deliveryCost() {
        showDeliveries();
        if (deliveries_.empty()) return;
        const DeliveryEntry& entry = deliveryAt(askIndex("Номер рейса", static_cast<int>(deliveries_.size())));
        const double pricePerKm = askNumber("Стоимость за километр");
        std::cout << "Стоимость рейса: " << formatNumber(entry.delivery->cost(pricePerKm)) << "\n";
    }

    void financeMenu() {
        while (true) {
            std::cout << "\n--- Финансы, бюджет и энергия ---\n"
                      << " 1. Показать счета\n"
                      << " 2. Пополнить счёт\n"
                      << " 3. Перевести между счетами\n"
                      << " 4. Заморозить счёт\n"
                      << " 5. Показать фонд зарплаты\n"
                      << " 6. Включить сотрудника в ведомость\n"
                      << " 7. Выплатить зарплату\n"
                      << " 8. Отметить выплату в ведомости\n"
                      << " 9. Показать бюджет\n"
                      << "10. Выделить средства по статье\n"
                      << "11. Списать средства по статье\n"
                      << "12. Перераспределить бюджет\n"
                      << "13. Закрыть бюджет\n"
                      << "14. Себестоимость по спецификации\n"
                      << "15. Прибыль по заказу и спецификации\n"
                      << "16. Показать электроэнергию\n"
                      << "17. Учесть расход электроэнергии\n"
                      << "18. Отметить пиковое потребление\n"
                      << "19. Сбросить период счётчика\n"
                      << " 0. Назад\n";
            try {
                switch (askInt("Действие")) {
                    case 0: return;
                    case 1: showAccounts(); break;
                    case 2: depositAccount(); break;
                    case 3: transferAccounts(); break;
                    case 4: freezeAccount(); break;
                    case 5: showPayroll(); break;
                    case 6: enrollPayroll(); break;
                    case 7: payPayroll(); break;
                    case 8: registerPayrollPayment(); break;
                    case 9: showBudget(); break;
                    case 10: allocateBudget(); break;
                    case 11: spendBudget(); break;
                    case 12: reallocateBudget(); break;
                    case 13: closeBudget(); break;
                    case 14: calculateFullCost(); break;
                    case 15: calculateProfit(); break;
                    case 16: showEnergy(); break;
                    case 17: consumeEnergy(); break;
                    case 18: registerPeakEnergy(); break;
                    case 19: resetEnergy(); break;
                    default: std::cout << "Неизвестный пункт меню.\n";
                }
            } catch (const FactoryException& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            }
        }
    }

    void showAccounts() {
        std::cout << "\nСчета:\n";
        for (std::size_t index = 0; index < accounts_.size(); ++index) {
            const AccountEntry& entry = accounts_[index];
            std::cout << "  " << (index + 1) << ". " << entry.label
                      << " (" << entry.iban << ")"
                      << " | баланс: " << formatNumber(entry.account->balance()) << "\n";
        }
    }

    void depositAccount() {
        showAccounts();
        BankAccount& account = accountAt(askIndex("Номер счёта", static_cast<int>(accounts_.size())));
        const double amount = askNumber("Сумма пополнения");
        account.deposit(amount);
        std::cout << "Новый баланс: " << formatNumber(account.balance()) << "\n";
    }

    void transferAccounts() {
        showAccounts();
        const int fromNumber = askIndex("Номер счёта-источника", static_cast<int>(accounts_.size()));
        const int toNumber = askIndex("Номер счёта-получателя", static_cast<int>(accounts_.size()));
        const double amount = askNumber("Сумма перевода");
        accountAt(fromNumber).transferTo(accountAt(toNumber), amount);
        std::cout << "Перевод выполнен. Остаток источника: "
                  << formatNumber(accountAt(fromNumber).balance())
                  << ", получателя: " << formatNumber(accountAt(toNumber).balance()) << "\n";
    }

    void freezeAccount() {
        showAccounts();
        BankAccount& account = accountAt(askIndex("Номер счёта", static_cast<int>(accounts_.size())));
        account.freeze();
        std::cout << "Счёт заморожен\n";
    }

    void showPayroll() {
        std::cout << "\nВедомость заработной платы (фонд: " << formatNumber(payroll_.fund()) << "):\n";
        for (const int id : payrollEmployeeIds_) {
            const Employee& employee = findEmployee(id);
            std::cout << "  #" << employee.id() << " | " << employee.name()
                      << " | к выплате: " << formatNumber(employee.calculatePay()) << "\n";
        }
    }

    void enrollPayroll() {
        showEmployees();
        const Employee& employee = findEmployee(askInt("ID сотрудника"));
        if (std::find(payrollEmployeeIds_.begin(), payrollEmployeeIds_.end(), employee.id()) !=
            payrollEmployeeIds_.end()) {
            throw InvalidDataException("сотрудник уже в ведомости");
        }
        payroll_.enroll(employee);
        payrollEmployeeIds_.push_back(employee.id());
        std::cout << "Сотрудник " << employee.name() << " включён в ведомость. Фонд: "
                  << formatNumber(payroll_.fund()) << "\n";
    }

    void payPayroll() {
        const double fund = payroll_.fund();
        payroll_.payAll(accountAt(1), accountAt(4));
        std::cout << "Выплачено " << formatNumber(fund)
                  << " | основной счёт: " << formatNumber(accountAt(1).balance())
                  << " | зарплатный счёт: " << formatNumber(accountAt(4).balance()) << "\n";
    }

    void registerPayrollPayment() {
        payroll_.registerPayment();
        std::cout << "Выплата отмечена в ведомости; фонд: " << formatNumber(payroll_.fund()) << "\n";
    }

    void showBudget() {
        const Budget& budget = budget_;
        std::cout << "\nБюджет" << (budgetClosed_ ? " (закрыт)" : "") << ":\n";
        for (const std::string& item : budgetItems_) {
            std::cout << "  " << item << " | остаток: "
                      << formatNumber(budget.remaining(item)) << "\n";
        }
    }

    void allocateBudget() {
        const std::string item = askText("Статья бюджета");
        const double amount = askNumber("Сумма");
        if (amount <= 0) throw InvalidDataException("сумма должна быть положительной");
        budget_.allocate(item, amount);
        if (std::find(budgetItems_.begin(), budgetItems_.end(), item) == budgetItems_.end()) {
            budgetItems_.push_back(item);
        }
        std::cout << "Выделено " << formatNumber(amount) << " по статье «" << item
                  << "»; остаток: " << formatNumber(budget_.remaining(item)) << "\n";
    }

    void spendBudget() {
        showBudget();
        const std::string item = askText("Статья бюджета");
        const double amount = askNumber("Сумма расхода");
        if (amount <= 0) throw InvalidDataException("сумма должна быть положительной");
        budget_.spend(item, amount);
        std::cout << "Списано " << formatNumber(amount) << "; остаток по статье «" << item
                  << "»: " << formatNumber(budget_.remaining(item)) << "\n";
    }

    void reallocateBudget() {
        showBudget();
        const std::string from = askText("Статья-источник");
        const std::string to = askText("Статья-получатель");
        const double amount = askNumber("Сумма перераспределения");
        if (amount <= 0) throw InvalidDataException("сумма должна быть положительной");
        budget_.reallocate(from, to, amount);
        if (std::find(budgetItems_.begin(), budgetItems_.end(), to) == budgetItems_.end()) {
            budgetItems_.push_back(to);
        }
        std::cout << "Перераспределено " << formatNumber(amount) << ": остаток «" << from
                  << "» — " << formatNumber(budget_.remaining(from))
                  << ", «" << to << "» — " << formatNumber(budget_.remaining(to)) << "\n";
    }

    void closeBudget() {
        budget_.close();
        budgetClosed_ = true;
        std::cout << "Бюджет закрыт\n";
    }

    void calculateFullCost() {
        showBoms();
        const BillOfMaterials& bom = bomAt(askIndex("Номер спецификации", static_cast<int>(boms_.size())));
        const int units = askInt("Количество изделий");
        if (units <= 0) throw InvalidDataException("количество должно быть положительным");
        std::cout << "Полная себестоимость " << units << " ед.: "
                  << formatNumber(cost_.fullCost(bom, units)) << "\n";
    }

    void calculateProfit() {
        showSales();
        if (sales_.empty()) return;
        const SalesEntry& sale = saleAt(askIndex("Номер заказа клиента", static_cast<int>(sales_.size())));
        showBoms();
        const BillOfMaterials& bom = bomAt(askIndex("Номер спецификации", static_cast<int>(boms_.size())));
        const int units = askInt("Количество изделий");
        if (units <= 0) throw InvalidDataException("количество должно быть положительным");
        std::cout << "Выручка заказа: " << formatNumber(sale.order->total())
                  << " | себестоимость: " << formatNumber(cost_.fullCost(bom, units))
                  << " | прибыль: " << formatNumber(cost_.profit(*sale.order, bom, units)) << "\n";
    }

    void showEnergy() {
        std::cout << "Счёт за электроэнергию: " << formatNumber(energy_.bill()) << "\n";
    }

    void consumeEnergy() {
        const double kwh = askNumber("Расход, кВт·ч");
        energy_.consume(kwh);
        std::cout << "Учтено " << formatNumber(kwh) << " кВт·ч; счёт: "
                  << formatNumber(energy_.bill()) << "\n";
    }

    void registerPeakEnergy() {
        const double kwh = askNumber("Потребление за интервал, кВт·ч");
        const bool peak = energy_.registerPeak(kwh);
        std::cout << (peak ? "Зафиксирован новый пик потребления" : "Потребление не превысило пик")
                  << "; счёт: " << formatNumber(energy_.bill()) << "\n";
    }

    void resetEnergy() {
        energy_.resetPeriod();
        std::cout << "Период сброшен; счёт: " << formatNumber(energy_.bill()) << "\n";
    }

    void safetyMenu() {
        while (true) {
            std::cout << "\n--- Охрана труда и уведомления ---\n"
                      << " 1. Показать СИЗ\n"
                      << " 2. Допустить сотрудника к работе в СИЗ\n"
                      << " 3. Заменить СИЗ\n"
                      << " 4. Добавить СИЗ\n"
                      << " 5. Отметить сотрудника на инструктаже\n"
                      << " 6. Показать происшествия\n"
                      << " 7. Создать происшествие\n"
                      << " 8. Расследовать происшествие\n"
                      << " 9. Показать уведомления\n"
                      << "10. Опубликовать уведомление\n"
                      << " 0. Назад\n";
            try {
                switch (askInt("Действие")) {
                    case 0: return;
                    case 1: showGears(); break;
                    case 2: admitEmployee(); break;
                    case 3: replaceGear(); break;
                    case 4: addGear(); break;
                    case 5: signBriefing(); break;
                    case 6: showIncidents(); break;
                    case 7: createIncident(); break;
                    case 8: investigateIncident(); break;
                    case 9: showNotifications(); break;
                    case 10: publishNotification(); break;
                    default: std::cout << "Неизвестный пункт меню.\n";
                }
            } catch (const FactoryException& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << "\n";
            }
        }
    }

    void showGears() {
        std::cout << "\nСредства индивидуальной защиты:\n";
        for (std::size_t index = 0; index < gears_.size(); ++index) {
            const ProtectiveGear& gear = *gears_[index];
            std::cout << "  " << (index + 1) << ". " << gear.kind()
                      << " | ресурс: " << gear.wearLeft()
                      << (gear.wearLeft() == 0 ? " | ИЗНОШЕНО" : "") << "\n";
        }
    }

    void admitEmployee() {
        showEmployees();
        const Employee& employee = findEmployee(askInt("ID сотрудника"));
        showGears();
        if (gears_.empty()) return;
        ProtectiveGear& gear = gearAt(askIndex("Номер СИЗ", static_cast<int>(gears_.size())));
        briefing_.admit(employee, gear);
        std::cout << "Сотрудник " << employee.name() << " допущен к работе в СИЗ «"
                  << gear.kind() << "»; остаток ресурса: " << gear.wearLeft() << "\n";
    }

    void replaceGear() {
        showGears();
        if (gears_.empty()) return;
        ProtectiveGear& gear = gearAt(askIndex("Номер СИЗ", static_cast<int>(gears_.size())));
        const int newWear = askInt("Новый ресурс");
        if (newWear < 0) throw InvalidDataException("ресурс не может быть отрицательным");
        gear.replace(newWear);
        std::cout << "СИЗ «" << gear.kind() << "» заменено, ресурс: " << gear.wearLeft() << "\n";
    }

    void addGear() {
        const std::string kind = askText("Вид СИЗ");
        const int wear = askInt("Ресурс");
        if (wear < 0) throw InvalidDataException("ресурс не может быть отрицательным");
        gears_.push_back(std::make_unique<ProtectiveGear>(kind, wear));
        std::cout << "Добавлено СИЗ №" << gears_.size() << ": " << kind << "\n";
    }

    void signBriefing() {
        showEmployees();
        const Employee& employee = findEmployee(askInt("ID сотрудника"));
        briefing_.sign(employee);
        std::cout << "Сотрудник " << employee.name() << " отметился на инструктаже\n";
    }

    void showIncidents() {
        std::cout << "\nПроисшествия (в журнале службы охраны: "
                  << safetyService_.incidentsIn(workshop_) << "):\n";
        if (incidents_.empty()) {
            std::cout << "  Происшествий нет.\n";
            return;
        }
        for (std::size_t index = 0; index < incidents_.size(); ++index) {
            const IncidentEntry& entry = incidents_[index];
            std::cout << "  " << (index + 1) << ". важность " << entry.severity
                      << " | " << (entry.investigated ? "расследовано" : "не расследовано")
                      << (entry.incident->requiresEvacuation() ? " | ТРЕБУЕТ ЭВАКУАЦИИ" : "") << "\n";
        }
    }

    void createIncident() {
        const int severity = askInt("Важность происшествия (1..5)");
        if (severity < 1 || severity > 5) throw InvalidDataException("важность должна быть от 1 до 5");
        auto incident = std::make_unique<Incident>(workshop_, severity);
        safetyService_.handle(*incident, workshop_);
        incidents_.push_back(IncidentEntry{std::move(incident), severity, false});
        std::cout << "Происшествие №" << incidents_.size() << " зарегистрировано";
        if (severity >= 4) std::cout << "; цех эвакуирован, линии остановлены";
        std::cout << "\n";
    }

    void investigateIncident() {
        showIncidents();
        if (incidents_.empty()) return;
        IncidentEntry& entry = incidentAt(askIndex("Номер происшествия", static_cast<int>(incidents_.size())));
        entry.incident->investigate();
        entry.investigated = true;
        std::cout << "Происшествие расследовано\n";
    }

    void showNotifications() {
        const std::vector<std::string> messages = center_.readAll();
        if (messages.empty()) {
            std::cout << "Непрочитанных уведомлений нет.\n";
            return;
        }
        std::cout << "\nУведомления:\n";
        for (const std::string& message : messages) {
            std::cout << "  " << message << "\n";
        }
    }

    void publishNotification() {
        const std::string text = askText("Текст уведомления");
        center_.publish(text);
        std::cout << "Уведомление опубликовано\n";
    }

    void showReport() {
        int workers = 0;
        int engineers = 0;
        for (const auto& employee : employees_) {
            if (dynamic_cast<const Worker*>(employee.get()) != nullptr) ++workers;
            else if (dynamic_cast<const Engineer*>(employee.get()) != nullptr) ++engineers;
        }
        int runningLines = 0;
        for (const auto& line : lines_) {
            if (line->isRunning()) ++runningLines;
        }
        int criticalMachines = 0;
        for (const auto& machine : machines_) {
            if (machine->hasCriticalReadings()) ++criticalMachines;
        }
        int shippedBatches = 0;
        for (const BatchEntry& entry : batches_) {
            if (entry.shipped) ++shippedBatches;
        }
        int unpaidSales = 0;
        int fulfilledSales = 0;
        for (const SalesEntry& entry : sales_) {
            if (entry.invoice && !entry.invoice->isPaid()) ++unpaidSales;
            if (entry.fulfilled) ++fulfilledSales;
        }
        int unpaidPurchases = 0;
        int pendingPurchases = 0;
        for (const PurchaseEntry& entry : purchases_) {
            if (!entry.paid) ++unpaidPurchases;
            if (!entry.received) ++pendingPurchases;
        }
        int openDefects = 0;
        for (const DefectEntry& entry : defects_) {
            if (!entry.resolved) ++openDefects;
        }

        std::cout << "\nСводка завода за " << currentYear_ << " год:\n"
                  << "  Сотрудников: " << employees_.size()
                  << " (рабочих: " << workers << ", инженеров: " << engineers
                  << "), фонд зарплаты: " << formatNumber(payroll_.fund()) << "\n"
                  << "  Основной счёт: " << formatNumber(accountAt(1).balance())
                  << ", зарплатный счёт: " << formatNumber(accountAt(4).balance()) << "\n"
                  << "  Сырьё на складе «" << raw_.name() << "»: сталь " << raw_.stockOf("ST")
                  << ", алюминий " << raw_.stockOf("AL") << ", пластик " << raw_.stockOf("PL") << "\n"
                  << "  Готовая продукция на складе «" << ready_.name() << "»: шестерни " << ready_.stockOf("GR")
                  << ", валы " << ready_.stockOf("SH") << ", корпуса " << ready_.stockOf("KR") << "\n"
                  << "  Станков: " << machines_.size() << " (с критическими показаниями: "
                  << criticalMachines << "), линий: " << lines_.size()
                  << " (работает: " << runningLines << ")\n"
                  << "  Производственный план: " << formatNumber(plan_.completion(), 1) << "%"
                  << (plan_.isFulfilled() ? " (выполнен)" : " (не выполнен)")
                  << ", партий: " << batches_.size() << " (отгружено: " << shippedBatches << ")\n"
                  << "  Контроль качества: проверок " << inspector_->inspectionCount()
                  << ", открытых дефектов: " << openDefects << "\n"
                  << "  Закупки: " << purchases_.size() << " (не оплачено: " << unpaidPurchases
                  << ", не принято: " << pendingPurchases << ")\n"
                  << "  Продажи: " << sales_.size() << " (отгружено: " << fulfilledSales
                  << ", неоплаченных счетов: " << unpaidSales << ")\n"
                  << "  Происшествия: " << incidents_.size()
                  << ", энергия: счёт " << formatNumber(energy_.bill()) << "\n";
    }

    void changeYear() {
        const int year = askInt("Новый текущий год");
        if (year < 2000 || year > 2200) throw InvalidDataException("год должен быть в диапазоне 2000..2200");
        currentYear_ = year;
        std::cout << "Текущий год: " << currentYear_ << "\n";
    }

    int currentYear_;
    int nextEmployeeId_;
    Warehouse raw_;
    Warehouse ready_;
    ProductionPlan plan_;
    CostCalculator cost_;
    EnergyMeter energy_;
    SafetyBriefing briefing_;
    Workshop workshop_;

    Payroll payroll_;
    Budget budget_;
    ShiftSchedule schedule_;
    SafetyService safetyService_;
    NotificationCenter center_;
    DowntimeLog downtime_;
    bool budgetClosed_ = false;

    std::vector<AccountEntry> accounts_;
    std::vector<SupplierEntry> suppliers_;
    std::vector<CustomerEntry> customers_;
    std::vector<std::unique_ptr<Material>> materials_;
    std::vector<std::unique_ptr<Product>> products_;
    std::vector<std::unique_ptr<Employee>> employees_;
    std::vector<std::unique_ptr<Shift>> shifts_;
    std::vector<CardEntry> cards_;
    std::vector<std::unique_ptr<Machine>> machines_;
    std::vector<std::unique_ptr<SparePart>> spareParts_;
    std::vector<TicketEntry> tickets_;
    std::vector<std::unique_ptr<ProductionLine>> lines_;
    std::vector<std::unique_ptr<BillOfMaterials>> boms_;
    std::vector<OrderEntry> orders_;
    std::vector<BatchEntry> batches_;
    std::vector<std::unique_ptr<QualityStandard>> standards_;
    std::unique_ptr<QualityInspector> inspector_;
    std::vector<DefectEntry> defects_;
    std::vector<LabEntry> labTests_;
    std::vector<PurchaseEntry> purchases_;
    std::vector<SalesEntry> sales_;
    std::vector<TruckEntry> trucks_;
    std::vector<DeliveryEntry> deliveries_;
    std::unique_ptr<InventoryAudit> audit_;
    std::vector<std::unique_ptr<ProtectiveGear>> gears_;
    std::vector<IncidentEntry> incidents_;
    std::vector<std::string> budgetItems_;
    std::vector<int> payrollEmployeeIds_;
};

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    try {
        FactoryApp app;
        app.run();
    } catch (const std::exception& error) {
        std::cout << "Критическая ошибка: " << error.what() << "\n";
        return 1;
    }
    return 0;
}
