#include "hotel_console.hpp"
#include "console_io.hpp"

using namespace cli;

void ConsoleApp::staffMenu() {
    while (true) {
        std::cout << "\n--- Персонал и смены ---\n"
                  << "1. Показать сотрудников\n"
                  << "2. Начать смену\n"
                  << "3. Завершить смену\n"
                  << "4. Назначить смену в графике\n"
                  << "5. Отменить смену в графике\n"
                  << "6. Показать число смен сотрудника\n"
                  << "7. Повысить зарплату\n"
                  << "8. Выдать бонус подчинённому\n"
                  << "9. Добавить язык администратору\n"
                  << "0. Назад\n";
        try {
            switch (askInt("Действие")) {
                case 0: return;
                case 1: showEmployees(); break;
                case 2: startEmployeeShift(); break;
                case 3: endEmployeeShift(); break;
                case 4: scheduleEmployee(); break;
                case 5: cancelEmployeeSchedule(); break;
                case 6: showEmployeeShifts(); break;
                case 7: raiseEmployeeSalary(); break;
                case 8: awardEmployeeBonus(); break;
                case 9: addReceptionistLanguage(); break;
                default: std::cout << "Неизвестный пункт меню.\n";
            }
        } catch (const HotelException& error) {
            std::cout << "Ошибка: " << error.what() << "\n";
        } catch (const std::exception& error) {
            std::cout << "Ошибка: " << error.what() << "\n";
        }
    }
}

void ConsoleApp::showEmployees() {
    std::cout << "\nПерсонал (бюджет бонусов менеджера: "
              << manager_->bonusBudget().format() << "):\n";
    for (const auto& employeePtr : employees_) {
        const Employee& employee = *employeePtr;
        std::cout << "  #" << employee.employeeId() << " | " << employee.describe()
                  << " | на смене: " << (employee.isOnDuty() ? "да" : "нет")
                  << " | к выплате: " << employee.calculatePay().format() << "\n";
    }
}

void ConsoleApp::startEmployeeShift() {
    Employee& employee = findEmployee(askInt("ID сотрудника"));
    employee.startShift();
    std::cout << employee.fullName() << " начал(а) смену.\n";
}

void ConsoleApp::endEmployeeShift() {
    Employee& employee = findEmployee(askInt("ID сотрудника"));
    employee.endShift();
    std::cout << employee.fullName() << " завершил(а) смену.\n";
}

void ConsoleApp::scheduleEmployee() {
    const Employee& employee = findEmployee(askInt("ID сотрудника"));
    const int day = askInt("День смены");
    schedule_.assign(employee, Date(day));
    std::cout << "Смена назначена. Всего смен у сотрудника: "
              << schedule_.shiftsOf(employee.employeeId()) << "\n";
}

void ConsoleApp::cancelEmployeeSchedule() {
    const Employee& employee = findEmployee(askInt("ID сотрудника"));
    const int day = askInt("День смены");
    schedule_.cancel(employee, Date(day));
    std::cout << "Смена отменена. Осталось смен: "
              << schedule_.shiftsOf(employee.employeeId()) << "\n";
}

void ConsoleApp::showEmployeeShifts() {
    const Employee& employee = findEmployee(askInt("ID сотрудника"));
    std::cout << employee.fullName() << ": смен в графике "
              << schedule_.shiftsOf(employee.employeeId())
              << ", работает в текущий день: "
              << (schedule_.isWorking(employee.employeeId(), Date(currentDay_)) ? "да" : "нет")
              << "\n";
}

void ConsoleApp::raiseEmployeeSalary() {
    Employee& employee = findEmployee(askInt("ID сотрудника"));
    employee.raiseSalary(askInt("Процент повышения"));
    std::cout << "Новый оклад " << employee.fullName() << ": "
              << employee.salary().format() << "\n";
}

void ConsoleApp::awardEmployeeBonus() {
    const Employee& employee = findEmployee(askInt("ID сотрудника"));
    const Money bonus = askMoney("Сумма бонуса");
    manager_->awardBonus(employee, bonus);
    std::cout << "Бонус " << bonus.format() << " выдан: " << employee.fullName()
              << ". Остаток бюджета: " << manager_->bonusBudget().format() << "\n";
}

void ConsoleApp::addReceptionistLanguage() {
    const std::string language = askText("Язык");
    receptionist_->addLanguage(language);
    std::cout << "Администратор " << receptionist_->fullName() << " (стойка №"
              << receptionist_->deskNumber() << ") говорит на языке: " << language << "\n";
}

void ConsoleApp::housekeepingMenu() {
    while (true) {
        std::cout << "\n--- Хозяйственная служба и склад ---\n"
                  << "1. Показать номера на уборке и в ремонте\n"
                  << "2. Выполнить уборку номера\n"
                  << "3. Создать и закрыть заявку на ремонт\n"
                  << "4. Показать склад\n"
                  << "5. Списать материал\n"
                  << "6. Пополнить материал\n"
                  << "7. Показать забытые вещи\n"
                  << "8. Добавить забытую вещь\n"
                  << "9. Вернуть забытую вещь\n"
                  << "0. Назад\n";
        try {
            switch (askInt("Действие")) {
                case 0: return;
                case 1: showRoomsForService(); break;
                case 2: completeCleaning(); break;
                case 3: resolveMaintenance(); break;
                case 4: showInventory(); break;
                case 5: consumeInventory(); break;
                case 6: restockInventory(); break;
                case 7: showLostItems(); break;
                case 8: addLostItem(); break;
                case 9: claimLostItem(); break;
                default: std::cout << "Неизвестный пункт меню.\n";
            }
        } catch (const HotelException& error) {
            std::cout << "Ошибка: " << error.what() << "\n";
        } catch (const std::exception& error) {
            std::cout << "Ошибка: " << error.what() << "\n";
        }
    }
}

void ConsoleApp::showRoomsForService() {
    std::cout << "\nНомера на уборке или в ремонте:\n";
    int found = 0;
    for (const auto& roomPtr : rooms_) {
        const Room& room = *roomPtr;
        if (room.status() == RoomStatus::Cleaning || room.status() == RoomStatus::Maintenance) {
            std::cout << "  " << room.number() << " | этаж " << room.floor()
                      << " | " << room.statusName() << "\n";
            ++found;
        }
    }
    if (found == 0) std::cout << "  Таких номеров нет.\n";
}

void ConsoleApp::completeCleaning() {
    std::cout << "Горничные:\n";
    for (const Housekeeper* housekeeper : housekeepers_) {
        std::cout << "  #" << housekeeper->employeeId() << " | " << housekeeper->fullName()
                  << " | этаж " << housekeeper->assignedFloor()
                  << " | выполнено задач: " << housekeeper->tasksDone() << "\n";
    }
    Room& room = findRoom(askInt("Номер комнаты"));
    Housekeeper& housekeeper = findHousekeeper(askInt("ID горничной"));
    CleaningTask task(room, housekeeper);
    task.complete();
    std::cout << "Уборка выполнена. Статус номера: " << room.statusName()
              << ", задач у горничной: " << housekeeper.tasksDone() << "\n";
}

void ConsoleApp::resolveMaintenance() {
    Room& room = findRoom(askInt("Номер комнаты"));
    const std::string description = askText("Описание поломки");
    const Money repairCost = askMoney("Стоимость ремонта");
    const int id = nextMaintenanceId_;
    MaintenanceRequest request(id, room, description);
    request.assign(*technician_);
    request.resolve(repairCost);
    ++nextMaintenanceId_;
    std::cout << "Заявка №" << id << " закрыта. Статус номера: " << room.statusName()
              << ", стоимость: " << request.cost().format()
              << ", закрытых заявок техника: " << technician_->requestsClosed() << "\n";
}

void ConsoleApp::showInventory() {
    std::cout << "\nСклад:\n";
    for (std::size_t index = 0; index < inventory_.size(); ++index) {
        const InventoryItem& item = inventory_[index];
        std::cout << "  " << (index + 1) << ". " << item.name()
                  << " | остаток: " << item.quantity()
                  << " | минимум: " << item.minimumLevel()
                  << (item.needsRestock() ? " | ПОРА ПОПОЛНИТЬ" : "") << "\n";
    }
}

void ConsoleApp::consumeInventory() {
    showInventory();
    InventoryItem& item = findInventoryItem(askInt("Номер позиции"));
    item.consume(askInt("Сколько списать"));
    std::cout << "Остаток «" << item.name() << "»: " << item.quantity() << "\n";
}

void ConsoleApp::restockInventory() {
    showInventory();
    InventoryItem& item = findInventoryItem(askInt("Номер позиции"));
    item.restock(askInt("Сколько добавить"));
    std::cout << "Остаток «" << item.name() << "»: " << item.quantity() << "\n";
}

void ConsoleApp::showLostItems() {
    if (lostItems_.empty()) {
        std::cout << "Забытых вещей нет.\n";
        return;
    }
    std::cout << "\nЗабытые вещи:\n";
    for (std::size_t index = 0; index < lostItems_.size(); ++index) {
        const LostItem& item = *lostItems_[index];
        std::cout << "  " << (index + 1) << ". " << item.description()
                  << " | номер " << item.room().number()
                  << " | найдено: " << item.foundDate().label();
        if (Date(currentDay_).isBefore(item.foundDate())) {
            std::cout << " | хранение: — (текущий день раньше находки)";
        } else {
            std::cout << " | дней хранения: " << item.daysStored(Date(currentDay_))
                      << (item.isExpired(Date(currentDay_)) ? " | ПРОСРОЧЕНО" : "");
        }
        std::cout << (item.isClaimed() ? " | возвращено" : " | ожидает владельца") << "\n";
    }
}

void ConsoleApp::addLostItem() {
    const std::string description = askText("Описание вещи");
    Room& room = findRoom(askInt("Номер комнаты"));
    const int foundDay = askInt("День находки");
    lostItems_.push_back(std::make_unique<LostItem>(description, room, Date(foundDay)));
    std::cout << "Добавлена забытая вещь №" << lostItems_.size() << "\n";
}

void ConsoleApp::claimLostItem() {
    showLostItems();
    if (lostItems_.empty()) return;
    LostItem& item = findLostItem(askInt("Номер вещи"));
    item.claim();
    std::cout << "Вещь «" << item.description() << "» возвращена владельцу.\n";
}

void ConsoleApp::feedbackMenu() {
    while (true) {
        std::cout << "\n--- Отзывы, уведомления и жалобы ---\n"
                  << "1. Оставить отзыв\n"
                  << "2. Показать отзывы\n"
                  << "3. Отправить уведомление гостю\n"
                  << "4. Создать жалобу\n"
                  << "5. Показать жалобы\n"
                  << "6. Эскалировать жалобу менеджеру\n"
                  << "7. Решить жалобу\n"
                  << "0. Назад\n";
        try {
            switch (askInt("Действие")) {
                case 0: return;
                case 1: addReview(); break;
                case 2: showReviews(); break;
                case 3: sendNotification(); break;
                case 4: addComplaint(); break;
                case 5: showComplaints(); break;
                case 6: escalateComplaint(); break;
                case 7: resolveComplaint(); break;
                default: std::cout << "Неизвестный пункт меню.\n";
            }
        } catch (const HotelException& error) {
            std::cout << "Ошибка: " << error.what() << "\n";
        } catch (const std::exception& error) {
            std::cout << "Ошибка: " << error.what() << "\n";
        }
    }
}

void ConsoleApp::addReview() {
    Guest& guest = hotel_.findGuest(askInt("ID гостя"));
    const int rating = askInt("Оценка (1..5)");
    const std::string text = askText("Текст отзыва");
    reviews_.push_back(std::make_unique<Review>(guest, rating, text, Date(currentDay_)));
    std::cout << "Спасибо за отзыв: " << reviews_.back()->summary() << "\n";
}

void ConsoleApp::showReviews() {
    if (reviews_.empty()) {
        std::cout << "Отзывов пока нет.\n";
        return;
    }
    std::cout << "\nОтзывы:\n";
    for (const auto& review : reviews_) {
        std::cout << "  " << review->summary() << "\n";
    }
}

void ConsoleApp::sendNotification() {
    Guest& guest = hotel_.findGuest(askInt("ID гостя"));
    const std::string message = askText("Текст уведомления");
    Notification notification(guest, message);
    notification.send();
    std::cout << "Уведомление отправлено гостю " << guest.fullName()
              << ": " << notification.preview() << "\n";
}

void ConsoleApp::addComplaint() {
    Guest& guest = hotel_.findGuest(askInt("ID гостя"));
    const std::string description = askText("Описание жалобы");
    complaints_.push_back(std::make_unique<Complaint>(guest, description));
    std::cout << "Создана жалоба №" << complaints_.size() << "\n";
}

void ConsoleApp::showComplaints() {
    if (complaints_.empty()) {
        std::cout << "Жалоб нет.\n";
        return;
    }
    std::cout << "\nЖалобы:\n";
    for (std::size_t index = 0; index < complaints_.size(); ++index) {
        const Complaint& complaint = *complaints_[index];
        std::cout << "  " << (index + 1) << ". " << complaint.description()
                  << " | " << (complaint.isOpen() ? "открыта" : "решена")
                  << " | компенсация: " << complaint.compensation().format()
                  << (complaint.needsEscalation() ? " | не передана менеджеру" : "")
                  << "\n";
    }
}

void ConsoleApp::escalateComplaint() {
    showComplaints();
    if (complaints_.empty()) return;
    Complaint& complaint = findComplaint(askInt("Номер жалобы"));
    complaint.escalateTo(*manager_);
    std::cout << "Жалоба передана менеджеру " << manager_->fullName() << ".\n";
}

void ConsoleApp::resolveComplaint() {
    showComplaints();
    if (complaints_.empty()) return;
    Complaint& complaint = findComplaint(askInt("Номер жалобы"));
    const Money compensation = askMoney("Сумма компенсации");
    complaint.resolve(compensation);
    std::cout << "Жалоба решена. Компенсация: " << complaint.compensation().format() << "\n";
}
