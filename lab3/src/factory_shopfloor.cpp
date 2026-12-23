#include "factory_console.hpp"
#include "console_io.hpp"

using namespace cli;

void FactoryApp::equipmentMenu() {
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

void FactoryApp::showMachines() {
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

void FactoryApp::addSensorToMachine() {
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

void FactoryApp::operateMachine() {
    Machine& machine = machineAt(askIndex("Номер станка", static_cast<int>(machines_.size())));
    const Worker& worker = workerById(askInt("ID рабочего"));
    const int hours = askInt("Часов работы");
    if (hours <= 0) throw InvalidDataException("число часов должно быть положительным");
    machine.operate(worker, hours, currentYear_);
    std::cout << machine.serial() << " отработал " << hours << " ч под управлением "
              << worker.name() << "\n";
}

void FactoryApp::breakDownMachine() {
    Machine& machine = machineAt(askIndex("Номер станка", static_cast<int>(machines_.size())));
    machine.breakDown();
    std::cout << "Станок " << machine.serial() << " сломан\n";
}

void FactoryApp::restoreMachine() {
    Machine& machine = machineAt(askIndex("Номер станка", static_cast<int>(machines_.size())));
    machine.restore();
    std::cout << "Станок " << machine.serial() << " восстановлен, счётчик обслуживания сброшен\n";
}

void FactoryApp::showSpareParts() {
    std::cout << "\nЗапасные части:\n";
    for (std::size_t index = 0; index < spareParts_.size(); ++index) {
        const SparePart& part = *spareParts_[index];
        std::cout << "  " << (index + 1) << ". " << part.partNumber()
                  << " | остаток: " << part.stock()
                  << " | цена: " << formatNumber(part.price())
                  << (part.needsRestock() ? " | ПОРА ПОПОЛНИТЬ" : "") << "\n";
    }
}

void FactoryApp::replenishSparePart() {
    showSpareParts();
    SparePart& part = sparePartAt(askIndex("Номер запчасти", static_cast<int>(spareParts_.size())));
    const int quantity = askInt("Сколько добавить");
    if (quantity <= 0) throw InvalidDataException("количество должно быть положительным");
    part.replenish(quantity);
    std::cout << "Остаток " << part.partNumber() << ": " << part.stock() << "\n";
}

void FactoryApp::consumeSparePart() {
    showSpareParts();
    SparePart& part = sparePartAt(askIndex("Номер запчасти", static_cast<int>(spareParts_.size())));
    const int quantity = askInt("Сколько списать");
    if (quantity <= 0) throw InvalidDataException("количество должно быть положительным");
    const double cost = part.consume(quantity);
    std::cout << "Списано " << quantity << " шт. " << part.partNumber()
              << " на сумму " << formatNumber(cost)
              << ", остаток: " << part.stock() << "\n";
}

void FactoryApp::showTickets() {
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

void FactoryApp::createTicket() {
    const int machineNumber = askIndex("Номер станка", static_cast<int>(machines_.size()));
    Machine& machine = machineAt(machineNumber);
    const std::string issue = askText("Описание неисправности");
    auto ticket = std::make_unique<MaintenanceTicket>(machine);
    ticket->describeIssue(issue);
    tickets_.push_back(TicketEntry{std::move(ticket), machineNumber, issue, false, 0});
    std::cout << "Создана заявка №" << tickets_.size() << " на " << machine.serial() << "\n";
}

void FactoryApp::assignTicketEngineer() {
    showTickets();
    if (tickets_.empty()) return;
    const int number = askIndex("Номер заявки", static_cast<int>(tickets_.size()));
    TicketEntry& entry = ticketAt(number);
    Engineer& engineer = engineerById(askInt("ID инженера"));
    entry.ticket->assignEngineer(engineer);
    std::cout << "Заявка №" << number << " назначена инженеру "
              << engineer.name() << "\n";
}

void FactoryApp::useTicketPart() {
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

void FactoryApp::closeTicket() {
    showTickets();
    if (tickets_.empty()) return;
    TicketEntry& entry = ticketAt(askIndex("Номер заявки", static_cast<int>(tickets_.size())));
    const double cost = entry.ticket->close();
    entry.closed = true;
    entry.cost = cost;
    std::cout << "Заявка закрыта. Стоимость ремонта: " << formatNumber(cost) << "\n";
}

void FactoryApp::recordDowntime() {
    const Machine& machine = machineAt(askIndex("Номер станка", static_cast<int>(machines_.size())));
    const int hours = askInt("Часов простоя");
    downtime_.record(machine, hours);
    std::cout << "Простой учтён. Всего простоев " << machine.serial() << ": "
              << downtime_.totalFor(machine) << " ч\n";
}

void FactoryApp::showMachineAvailability() {
    const Machine& machine = machineAt(askIndex("Номер станка", static_cast<int>(machines_.size())));
    const int plannedHours = askInt("Плановый фонд часов");
    if (plannedHours <= 0) throw InvalidDataException("плановый фонд часов должен быть положительным");
    std::cout << "Доступность " << machine.serial() << ": "
              << formatNumber(downtime_.availability(machine, plannedHours), 1)
              << "% (простой " << downtime_.totalFor(machine) << " ч из "
              << plannedHours << " ч)\n";
}

void FactoryApp::ageMachines() {
    for (const auto& machine : machines_) machine->passYear();
    std::cout << "Возраст всех станков увеличен на 1 год.\n";
    showMachines();
}

void FactoryApp::productionMenu() {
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

void FactoryApp::showLines() {
    std::cout << "\nПроизводственные линии:\n";
    for (std::size_t index = 0; index < lines_.size(); ++index) {
        const ProductionLine& line = *lines_[index];
        std::cout << "  " << (index + 1) << ". " << line.name()
                  << " | " << (line.isRunning() ? "работает" : "остановлена")
                  << " | производительность " << line.throughput() << " ед./ч\n";
    }
}

void FactoryApp::createLine() {
    const std::string name = askText("Название линии");
    lines_.push_back(std::make_unique<ProductionLine>(name));
    std::cout << "Создана линия «" << name << "»\n";
}

void FactoryApp::installMachineOnLine() {
    ProductionLine& line = lineAt(askIndex("Номер линии", static_cast<int>(lines_.size())));
    showMachines();
    Machine& machine = machineAt(askIndex("Номер станка", static_cast<int>(machines_.size())));
    line.install(machine);
    std::cout << "Станок " << machine.serial() << " установлен на линию «" << line.name()
              << "»; производительность " << line.throughput() << " ед./ч\n";
}

void FactoryApp::startLine() {
    ProductionLine& line = lineAt(askIndex("Номер линии", static_cast<int>(lines_.size())));
    line.start();
    std::cout << "Линия «" << line.name() << "» запущена\n";
}

void FactoryApp::stopLine() {
    ProductionLine& line = lineAt(askIndex("Номер линии", static_cast<int>(lines_.size())));
    line.emergencyStop();
    std::cout << "Линия «" << line.name() << "» остановлена\n";
}

void FactoryApp::showBoms() {
    std::cout << "\nСпецификации:\n";
    for (std::size_t index = 0; index < boms_.size(); ++index) {
        const BillOfMaterials& bom = *boms_[index];
        std::cout << "  " << (index + 1) << ". " << bom.product().title()
                  << " (" << bom.product().sku() << ")"
                  << " | себестоимость материалов: " << formatNumber(bom.unitCost()) << "\n";
    }
}

void FactoryApp::createBom() {
    showProducts();
    Product& product = productAt(askIndex("Номер изделия", static_cast<int>(products_.size())));
    boms_.push_back(std::make_unique<BillOfMaterials>(product));
    std::cout << "Создана спецификация изделия «" << product.title() << "»\n";
}

void FactoryApp::showProducts() {
    std::cout << "\nИзделия:\n";
    for (std::size_t index = 0; index < products_.size(); ++index) {
        const Product& product = *products_[index];
        std::cout << "  " << (index + 1) << ". " << product.sku() << " | " << product.title()
                  << " | цена за 1: " << formatNumber(product.priceFor(1))
                  << " | цена за 100: " << formatNumber(product.priceFor(100)) << "\n";
    }
}

void FactoryApp::addBomLine() {
    showBoms();
    BillOfMaterials& bom = bomAt(askIndex("Номер спецификации", static_cast<int>(boms_.size())));
    showMaterials();
    const Material& material = materialAt(askIndex("Номер материала", static_cast<int>(materials_.size())));
    const int perUnit = askInt("Количество на единицу изделия");
    if (perUnit <= 0) throw InvalidDataException("количество на единицу должно быть положительным");
    bom.addLine(BomLine(material, perUnit));
    std::cout << "Строка добавлена. Себестоимость материалов: " << formatNumber(bom.unitCost()) << "\n";
}

void FactoryApp::showOrders() {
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

void FactoryApp::createOrder() {
    showBoms();
    const int bomNumber = askIndex("Номер спецификации", static_cast<int>(boms_.size()));
    const int planned = askInt("Плановый выпуск");
    auto order = std::make_unique<ProductionOrder>(bomAt(bomNumber), planned);
    plan_.include(*order);
    orders_.push_back(OrderEntry{std::move(order), bomNumber, false});
    std::cout << "Создан производственный заказ №" << orders_.size() << "\n";
}

void FactoryApp::launchOrder() {
    showOrders();
    if (orders_.empty()) return;
    OrderEntry& entry = orderAt(askIndex("Номер заказа", static_cast<int>(orders_.size())));
    Warehouse& warehouse = chooseWarehouse("С какого склада списать материалы");
    entry.order->launch(warehouse);
    entry.launched = true;
    std::cout << "Заказ запущен, материалы списаны со склада «" << warehouse.name() << "»\n";
}

void FactoryApp::produceOrder() {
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

void FactoryApp::showBatches() {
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

void FactoryApp::showPlan() {
    std::cout << "Выполнение производственного плана: "
              << formatNumber(plan_.completion(), 1) << "% | "
              << (plan_.isFulfilled() ? "план выполнен" : "план не выполнен") << "\n";
}

void FactoryApp::showWorkshop() {
    std::cout << "Цех: часовая мощность " << workshop_.hourlyCapacity()
              << " ед./ч | на м²: " << formatNumber(workshop_.capacityPerSquareMeter(), 4)
              << " | истощённых рабочих: " << workshop_.exhaustedCount() << "\n";
}

void FactoryApp::evacuateWorkshop() {
    workshop_.evacuate();
    std::cout << "Цех эвакуирован, все производственные линии остановлены.\n";
}
