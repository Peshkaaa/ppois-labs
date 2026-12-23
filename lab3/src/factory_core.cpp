#include "factory_console.hpp"
#include "console_io.hpp"

using namespace cli;

FactoryApp::FactoryApp()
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

void FactoryApp::run() {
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

void FactoryApp::seed() {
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

Material& FactoryApp::materialAt(int number) { return *atIndex(materials_, number, "Материал"); }

Product& FactoryApp::productAt(int number) { return *atIndex(products_, number, "Изделие"); }

Shift& FactoryApp::shiftAt(int number) { return *atIndex(shifts_, number, "Смена"); }

Machine& FactoryApp::machineAt(int number) { return *atIndex(machines_, number, "Станок"); }

SparePart& FactoryApp::sparePartAt(int number) { return *atIndex(spareParts_, number, "Запчасть"); }

ProductionLine& FactoryApp::lineAt(int number) { return *atIndex(lines_, number, "Линия"); }

BillOfMaterials& FactoryApp::bomAt(int number) { return *atIndex(boms_, number, "Спецификация"); }

FactoryApp::OrderEntry& FactoryApp::orderAt(int number) { return atIndex(orders_, number, "Заказ"); }

FactoryApp::BatchEntry& FactoryApp::batchAt(int number) { return atIndex(batches_, number, "Партия"); }

QualityStandard& FactoryApp::standardAt(int number) { return *atIndex(standards_, number, "Стандарт"); }

FactoryApp::DefectEntry& FactoryApp::defectAt(int number) { return atIndex(defects_, number, "Дефект"); }

FactoryApp::LabEntry& FactoryApp::labAt(int number) { return atIndex(labTests_, number, "Испытание"); }

FactoryApp::PurchaseEntry& FactoryApp::purchaseAt(int number) { return atIndex(purchases_, number, "Закупка"); }

FactoryApp::SalesEntry& FactoryApp::saleAt(int number) { return atIndex(sales_, number, "Заказ клиента"); }

FactoryApp::TruckEntry& FactoryApp::truckAt(int number) { return atIndex(trucks_, number, "Грузовик"); }

FactoryApp::DeliveryEntry& FactoryApp::deliveryAt(int number) { return atIndex(deliveries_, number, "Рейс"); }

FactoryApp::TicketEntry& FactoryApp::ticketAt(int number) { return atIndex(tickets_, number, "Заявка"); }

FactoryApp::CardEntry& FactoryApp::cardAt(int number) { return atIndex(cards_, number, "Пропуск"); }

FactoryApp::IncidentEntry& FactoryApp::incidentAt(int number) { return atIndex(incidents_, number, "Происшествие"); }

BankAccount& FactoryApp::accountAt(int number) { return *atIndex(accounts_, number, "Счёт").account; }

Supplier& FactoryApp::supplierAt(int number) { return *atIndex(suppliers_, number, "Поставщик").supplier; }

FactoryApp::SupplierEntry& FactoryApp::supplierAtEntry(int number) { return atIndex(suppliers_, number, "Поставщик"); }

Customer& FactoryApp::customerAt(int number) { return *atIndex(customers_, number, "Клиент").customer; }

ProtectiveGear& FactoryApp::gearAt(int number) { return *atIndex(gears_, number, "СИЗ"); }

Employee& FactoryApp::findEmployee(int id) {
    for (const auto& employee : employees_) {
        if (employee->id() == id) return *employee;
    }
    throw ItemNotFoundException("сотрудник " + std::to_string(id));
}

Worker& FactoryApp::workerById(int id) {
    Employee& employee = findEmployee(id);
    Worker* worker = dynamic_cast<Worker*>(&employee);
    if (worker == nullptr) throw InvalidDataException("сотрудник не является рабочим: " + std::to_string(id));
    return *worker;
}

Engineer& FactoryApp::engineerById(int id) {
    Employee& employee = findEmployee(id);
    Engineer* engineer = dynamic_cast<Engineer*>(&employee);
    if (engineer == nullptr) throw InvalidDataException("сотрудник не является инженером: " + std::to_string(id));
    return *engineer;
}

Warehouse& FactoryApp::chooseWarehouse(const std::string& prompt) {
    while (true) {
        const int choice = askInt(prompt + " (1 — " + raw_.name() + ", 2 — " + ready_.name() + ")");
        if (choice == 1) return raw_;
        if (choice == 2) return ready_;
        std::cout << "Ошибка: выберите 1 или 2.\n";
    }
}

void FactoryApp::printMainMenu() {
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

void FactoryApp::showReport() {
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

void FactoryApp::changeYear() {
    const int year = askInt("Новый текущий год");
    if (year < 2000 || year > 2200) throw InvalidDataException("год должен быть в диапазоне 2000..2200");
    currentYear_ = year;
    std::cout << "Текущий год: " << currentYear_ << "\n";
}
