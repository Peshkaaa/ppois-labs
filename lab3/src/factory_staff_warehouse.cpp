#include "factory_console.hpp"
#include "console_io.hpp"

using namespace cli;

void FactoryApp::staffMenu() {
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

void FactoryApp::showEmployees() {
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

void FactoryApp::hireWorker() {
    const std::string name = askText("Имя рабочего");
    const double salary = askNumber("Оклад");
    const double bonus = askNumber("Премия за единицу продукции");
    if (bonus < 0) throw InvalidDataException("премия не может быть отрицательной");
    const int id = nextEmployeeId_;
    employees_.push_back(std::make_unique<Worker>(name, id, salary, bonus));
    ++nextEmployeeId_;
    std::cout << "Нанят рабочий #" << id << ": " << name << "\n";
}

void FactoryApp::hireEngineer() {
    const std::string name = askText("Имя инженера");
    const double salary = askNumber("Оклад");
    const std::string specialization = askText("Специализация (например, mechanics или cnc)");
    const int id = nextEmployeeId_;
    employees_.push_back(std::make_unique<Engineer>(name, id, salary, specialization));
    ++nextEmployeeId_;
    std::cout << "Нанят инженер #" << id << ": " << name << " (" << specialization << ")\n";
}

void FactoryApp::trainEmployee() {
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

void FactoryApp::checkEmployeeSkill() {
    const Employee& employee = findEmployee(askInt("ID сотрудника"));
    const std::string skill = askText("Навык");
    std::cout << employee.name() << " (" << currentYear_ << "): навык «" << skill << "» — "
              << (employee.hasSkill(skill, currentYear_) ? "есть" : "нет") << "\n";
}

void FactoryApp::raiseEmployeeSalary() {
    Employee& employee = findEmployee(askInt("ID сотрудника"));
    employee.raiseSalary(askNumber("Процент повышения"));
    std::cout << "Новый оклад " << employee.name() << ": " << formatNumber(employee.salary()) << "\n";
}

void FactoryApp::showShifts() {
    std::cout << "\nСмены:\n";
    for (std::size_t index = 0; index < shifts_.size(); ++index) {
        const Shift& shift = *shifts_[index];
        std::cout << "  " << (index + 1) << ". " << shift.title()
                  << " | " << shift.startHour() << ":00—" << shift.endHour() << ":00"
                  << " | длительность " << shift.duration() << " ч\n";
    }
}

void FactoryApp::addShift() {
    const std::string title = askText("Название смены");
    const int start = askInt("Час начала (0..23)");
    const int end = askInt("Час окончания (1..24)");
    auto shift = std::make_unique<Shift>(title, start, end);
    schedule_.addShift(*shift);
    shifts_.push_back(std::move(shift));
    std::cout << "Добавлена смена: " << title << " (" << start << ":00—" << end << ":00)\n";
}

void FactoryApp::scheduleEmployee() {
    const Employee& employee = findEmployee(askInt("ID сотрудника"));
    showShifts();
    Shift& shift = shiftAt(askIndex("Номер смены", static_cast<int>(shifts_.size())));
    schedule_.scheduleEmployee(employee, shift);
    std::cout << "Сотрудник " << employee.name() << " назначен на смену «" << shift.title() << "»\n";
}

void FactoryApp::showEmployeeHours() {
    const Employee& employee = findEmployee(askInt("ID сотрудника"));
    std::cout << "Сотрудник " << employee.name() << ": часов в графике — "
              << schedule_.hoursFor(employee) << "\n";
}

void FactoryApp::accessCardsMenu() {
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

void FactoryApp::showCards() {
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

void FactoryApp::issueCard() {
    Employee& employee = findEmployee(askInt("ID сотрудника"));
    cards_.push_back(CardEntry{std::make_unique<AccessCard>(employee), employee.name(), false});
    std::cout << "Выдан пропуск №" << cards_.size() << " сотруднику " << employee.name() << "\n";
}

void FactoryApp::grantCardZone() {
    showCards();
    if (cards_.empty()) return;
    CardEntry& entry = cardAt(askIndex("Номер пропуска", static_cast<int>(cards_.size())));
    const std::string zone = askText("Зона");
    entry.card->grant(zone);
    std::cout << "Зона «" << zone << "» разрешена для " << entry.owner << "\n";
}

void FactoryApp::blockCard() {
    showCards();
    if (cards_.empty()) return;
    CardEntry& entry = cardAt(askIndex("Номер пропуска", static_cast<int>(cards_.size())));
    entry.card->block();
    entry.blocked = true;
    std::cout << "Пропуск " << entry.owner << " заблокирован\n";
}

void FactoryApp::checkCardEntry() {
    showCards();
    if (cards_.empty()) return;
    const CardEntry& entry = cardAt(askIndex("Номер пропуска", static_cast<int>(cards_.size())));
    const std::string zone = askText("Зона для прохода");
    entry.card->enter(zone);
    std::cout << "Доступ разрешён: " << entry.owner << " → «" << zone << "»\n";
}

void FactoryApp::warehouseMenu() {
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

void FactoryApp::showWarehouseStock() {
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

void FactoryApp::showMaterials() {
    std::cout << "\nМатериалы:\n";
    for (std::size_t index = 0; index < materials_.size(); ++index) {
        const Material& material = *materials_[index];
        std::cout << "  " << (index + 1) << ". " << material.code() << " | " << material.title()
                  << " | цена за ед.: " << formatNumber(material.costOf(1))
                  << " | вес за ед.: " << formatNumber(material.weightOf(1), 2) << "\n";
    }
}

void FactoryApp::repriceMaterial() {
    Material& material = materialAt(askIndex("Номер материала", static_cast<int>(materials_.size())));
    material.reprice(askNumber("Новая цена за единицу"));
    std::cout << "Новая цена " << material.title() << ": " << formatNumber(material.costOf(1)) << "\n";
}

void FactoryApp::storeMaterial() {
    Warehouse& warehouse = chooseWarehouse("На какой склад положить");
    const Material& material = materialAt(askIndex("Номер материала", static_cast<int>(materials_.size())));
    warehouse.store(material.code(), askInt("Количество"));
    std::cout << "На складе «" << warehouse.name() << "» теперь " << warehouse.stockOf(material.code())
              << " ед. " << material.title() << "\n";
}

void FactoryApp::withdrawMaterial() {
    Warehouse& warehouse = chooseWarehouse("С какого склада списать");
    const Material& material = materialAt(askIndex("Номер материала", static_cast<int>(materials_.size())));
    warehouse.withdraw(material.code(), askInt("Количество"));
    std::cout << "На складе «" << warehouse.name() << "» осталось " << warehouse.stockOf(material.code())
              << " ед. " << material.title() << "\n";
}

void FactoryApp::transferMaterial() {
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

void FactoryApp::checkReorderRule() {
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

void FactoryApp::createAudit() {
    const int year = askInt("Год инвентаризации");
    audit_ = std::make_unique<InventoryAudit>(year);
    std::cout << "Создан акт инвентаризации за " << year << " год. Внесите пересчёт по материалам.\n";
}

void FactoryApp::recordAuditCount() {
    if (!audit_) throw InvalidOrderStateException("сначала создайте инвентаризацию");
    const Material& material = materialAt(askIndex("Номер материала", static_cast<int>(materials_.size())));
    const int quantity = askInt("Пересчитанное количество");
    if (quantity < 0) throw InvalidDataException("количество не может быть отрицательным");
    audit_->recordCount(material, quantity);
    std::cout << "В акт записано: " << material.title() << " — " << quantity << "\n";
}

void FactoryApp::showAuditDiscrepancies() {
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

void FactoryApp::signAudit() {
    if (!audit_) throw InvalidOrderStateException("сначала создайте инвентаризацию");
    const std::string auditor = askText("ФИО подписанта");
    audit_->sign(auditor);
    std::cout << "Акт подписан: " << auditor << "\n";
}

void FactoryApp::checkAuditAge() {
    if (!audit_) throw InvalidOrderStateException("сначала создайте инвентаризацию");
    std::cout << "Акт " << (audit_->isOutdated(currentYear_) ? "устарел" : "актуален")
              << " для " << currentYear_ << " года\n";
}
