#include "factory_console.hpp"
#include "console_io.hpp"

using namespace cli;

void FactoryApp::financeMenu() {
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

void FactoryApp::showAccounts() {
    std::cout << "\nСчета:\n";
    for (std::size_t index = 0; index < accounts_.size(); ++index) {
        const AccountEntry& entry = accounts_[index];
        std::cout << "  " << (index + 1) << ". " << entry.label
                  << " (" << entry.iban << ")"
                  << " | баланс: " << formatNumber(entry.account->balance()) << "\n";
    }
}

void FactoryApp::depositAccount() {
    showAccounts();
    BankAccount& account = accountAt(askIndex("Номер счёта", static_cast<int>(accounts_.size())));
    const double amount = askNumber("Сумма пополнения");
    account.deposit(amount);
    std::cout << "Новый баланс: " << formatNumber(account.balance()) << "\n";
}

void FactoryApp::transferAccounts() {
    showAccounts();
    const int fromNumber = askIndex("Номер счёта-источника", static_cast<int>(accounts_.size()));
    const int toNumber = askIndex("Номер счёта-получателя", static_cast<int>(accounts_.size()));
    const double amount = askNumber("Сумма перевода");
    accountAt(fromNumber).transferTo(accountAt(toNumber), amount);
    std::cout << "Перевод выполнен. Остаток источника: "
              << formatNumber(accountAt(fromNumber).balance())
              << ", получателя: " << formatNumber(accountAt(toNumber).balance()) << "\n";
}

void FactoryApp::freezeAccount() {
    showAccounts();
    BankAccount& account = accountAt(askIndex("Номер счёта", static_cast<int>(accounts_.size())));
    account.freeze();
    std::cout << "Счёт заморожен\n";
}

void FactoryApp::showPayroll() {
    std::cout << "\nВедомость заработной платы (фонд: " << formatNumber(payroll_.fund()) << "):\n";
    for (const int id : payrollEmployeeIds_) {
        const Employee& employee = findEmployee(id);
        std::cout << "  #" << employee.id() << " | " << employee.name()
                  << " | к выплате: " << formatNumber(employee.calculatePay()) << "\n";
    }
}

void FactoryApp::enrollPayroll() {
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

void FactoryApp::payPayroll() {
    const double fund = payroll_.fund();
    payroll_.payAll(accountAt(1), accountAt(4));
    std::cout << "Выплачено " << formatNumber(fund)
              << " | основной счёт: " << formatNumber(accountAt(1).balance())
              << " | зарплатный счёт: " << formatNumber(accountAt(4).balance()) << "\n";
}

void FactoryApp::registerPayrollPayment() {
    payroll_.registerPayment();
    std::cout << "Выплата отмечена в ведомости; фонд: " << formatNumber(payroll_.fund()) << "\n";
}

void FactoryApp::showBudget() {
    const Budget& budget = budget_;
    std::cout << "\nБюджет" << (budgetClosed_ ? " (закрыт)" : "") << ":\n";
    for (const std::string& item : budgetItems_) {
        std::cout << "  " << item << " | остаток: "
                  << formatNumber(budget.remaining(item)) << "\n";
    }
}

void FactoryApp::allocateBudget() {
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

void FactoryApp::spendBudget() {
    showBudget();
    const std::string item = askText("Статья бюджета");
    const double amount = askNumber("Сумма расхода");
    if (amount <= 0) throw InvalidDataException("сумма должна быть положительной");
    budget_.spend(item, amount);
    std::cout << "Списано " << formatNumber(amount) << "; остаток по статье «" << item
              << "»: " << formatNumber(budget_.remaining(item)) << "\n";
}

void FactoryApp::reallocateBudget() {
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

void FactoryApp::closeBudget() {
    budget_.close();
    budgetClosed_ = true;
    std::cout << "Бюджет закрыт\n";
}

void FactoryApp::calculateFullCost() {
    showBoms();
    const BillOfMaterials& bom = bomAt(askIndex("Номер спецификации", static_cast<int>(boms_.size())));
    const int units = askInt("Количество изделий");
    if (units <= 0) throw InvalidDataException("количество должно быть положительным");
    std::cout << "Полная себестоимость " << units << " ед.: "
              << formatNumber(cost_.fullCost(bom, units)) << "\n";
}

void FactoryApp::calculateProfit() {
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

void FactoryApp::showEnergy() {
    std::cout << "Счёт за электроэнергию: " << formatNumber(energy_.bill()) << "\n";
}

void FactoryApp::consumeEnergy() {
    const double kwh = askNumber("Расход, кВт·ч");
    energy_.consume(kwh);
    std::cout << "Учтено " << formatNumber(kwh) << " кВт·ч; счёт: "
              << formatNumber(energy_.bill()) << "\n";
}

void FactoryApp::registerPeakEnergy() {
    const double kwh = askNumber("Потребление за интервал, кВт·ч");
    const bool peak = energy_.registerPeak(kwh);
    std::cout << (peak ? "Зафиксирован новый пик потребления" : "Потребление не превысило пик")
              << "; счёт: " << formatNumber(energy_.bill()) << "\n";
}

void FactoryApp::resetEnergy() {
    energy_.resetPeriod();
    std::cout << "Период сброшен; счёт: " << formatNumber(energy_.bill()) << "\n";
}

void FactoryApp::safetyMenu() {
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

void FactoryApp::showGears() {
    std::cout << "\nСредства индивидуальной защиты:\n";
    for (std::size_t index = 0; index < gears_.size(); ++index) {
        const ProtectiveGear& gear = *gears_[index];
        std::cout << "  " << (index + 1) << ". " << gear.kind()
                  << " | ресурс: " << gear.wearLeft()
                  << (gear.wearLeft() == 0 ? " | ИЗНОШЕНО" : "") << "\n";
    }
}

void FactoryApp::admitEmployee() {
    showEmployees();
    const Employee& employee = findEmployee(askInt("ID сотрудника"));
    showGears();
    if (gears_.empty()) return;
    ProtectiveGear& gear = gearAt(askIndex("Номер СИЗ", static_cast<int>(gears_.size())));
    briefing_.admit(employee, gear);
    std::cout << "Сотрудник " << employee.name() << " допущен к работе в СИЗ «"
              << gear.kind() << "»; остаток ресурса: " << gear.wearLeft() << "\n";
}

void FactoryApp::replaceGear() {
    showGears();
    if (gears_.empty()) return;
    ProtectiveGear& gear = gearAt(askIndex("Номер СИЗ", static_cast<int>(gears_.size())));
    const int newWear = askInt("Новый ресурс");
    if (newWear < 0) throw InvalidDataException("ресурс не может быть отрицательным");
    gear.replace(newWear);
    std::cout << "СИЗ «" << gear.kind() << "» заменено, ресурс: " << gear.wearLeft() << "\n";
}

void FactoryApp::addGear() {
    const std::string kind = askText("Вид СИЗ");
    const int wear = askInt("Ресурс");
    if (wear < 0) throw InvalidDataException("ресурс не может быть отрицательным");
    gears_.push_back(std::make_unique<ProtectiveGear>(kind, wear));
    std::cout << "Добавлено СИЗ №" << gears_.size() << ": " << kind << "\n";
}

void FactoryApp::signBriefing() {
    showEmployees();
    const Employee& employee = findEmployee(askInt("ID сотрудника"));
    briefing_.sign(employee);
    std::cout << "Сотрудник " << employee.name() << " отметился на инструктаже\n";
}

void FactoryApp::showIncidents() {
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

void FactoryApp::createIncident() {
    const int severity = askInt("Важность происшествия (1..5)");
    if (severity < 1 || severity > 5) throw InvalidDataException("важность должна быть от 1 до 5");
    auto incident = std::make_unique<Incident>(workshop_, severity);
    safetyService_.handle(*incident, workshop_);
    incidents_.push_back(IncidentEntry{std::move(incident), severity, false});
    std::cout << "Происшествие №" << incidents_.size() << " зарегистрировано";
    if (severity >= 4) std::cout << "; цех эвакуирован, линии остановлены";
    std::cout << "\n";
}

void FactoryApp::investigateIncident() {
    showIncidents();
    if (incidents_.empty()) return;
    IncidentEntry& entry = incidentAt(askIndex("Номер происшествия", static_cast<int>(incidents_.size())));
    entry.incident->investigate();
    entry.investigated = true;
    std::cout << "Происшествие расследовано\n";
}

void FactoryApp::showNotifications() {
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

void FactoryApp::publishNotification() {
    const std::string text = askText("Текст уведомления");
    center_.publish(text);
    std::cout << "Уведомление опубликовано\n";
}
