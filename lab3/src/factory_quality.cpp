#include "factory_console.hpp"
#include "console_io.hpp"

using namespace cli;

void FactoryApp::qualityMenu() {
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

void FactoryApp::showStandards() {
    std::cout << "\nСтандарты качества:\n";
    for (std::size_t index = 0; index < standards_.size(); ++index) {
        std::cout << "  " << (index + 1) << ". " << standards_[index]->code() << "\n";
    }
}

void FactoryApp::createStandard() {
    const std::string code = askText("Код стандарта");
    const double maxRate = askNumber("Максимальная доля брака (0..1)");
    if (maxRate < 0 || maxRate > 1) throw InvalidDataException("доля брака должна быть от 0 до 1");
    standards_.push_back(std::make_unique<QualityStandard>(code, maxRate));
    std::cout << "Создан стандарт " << code << "\n";
}

void FactoryApp::tightenStandard() {
    showStandards();
    QualityStandard& standard = standardAt(askIndex("Номер стандарта", static_cast<int>(standards_.size())));
    standard.tighten(askNumber("Коэффициент ужесточения (0..1)"));
    std::cout << "Стандарт " << standard.code() << " ужесточён\n";
}

void FactoryApp::publishStandardRevision() {
    showStandards();
    QualityStandard& standard = standardAt(askIndex("Номер стандарта", static_cast<int>(standards_.size())));
    standard.publishRevision(askNumber("Новая допустимая доля брака (0..1)"));
    std::cout << "Опубликована новая редакция стандарта " << standard.code() << "\n";
}

void FactoryApp::inspectBatch() {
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

void FactoryApp::reworkBatch() {
    showBatches();
    if (batches_.empty()) return;
    BatchEntry& entry = batchAt(askIndex("Номер партии", static_cast<int>(batches_.size())));
    entry.batch->rework(askInt("Сколько дефектных единиц доработать"));
    std::cout << "Осталось брака: " << entry.batch->defects()
              << ", годных: " << entry.batch->goodUnits() << "\n";
}

void FactoryApp::shipBatch() {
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

void FactoryApp::showDefects() {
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

void FactoryApp::createDefect() {
    const std::string description = askText("Описание дефекта");
    const int severity = askInt("Важность (1..5)");
    if (severity < 1 || severity > 5) throw InvalidDataException("важность должна быть от 1 до 5");
    defects_.push_back(DefectEntry{std::make_unique<DefectReport>(description, severity),
                                   description, severity, false, ""});
    std::cout << "Создан отчёт о дефекте №" << defects_.size() << "\n";
}

void FactoryApp::escalateDefect() {
    showDefects();
    if (defects_.empty()) return;
    DefectEntry& entry = defectAt(askIndex("Номер дефекта", static_cast<int>(defects_.size())));
    entry.report->escalate();
    entry.severity = std::min(5, entry.severity + 1);
    std::cout << "Дефект эскалирован, важность: " << entry.severity << "\n";
}

void FactoryApp::assignDefect() {
    showDefects();
    if (defects_.empty()) return;
    DefectEntry& entry = defectAt(askIndex("Номер дефекта", static_cast<int>(defects_.size())));
    const Engineer& engineer = engineerById(askInt("ID инженера"));
    entry.report->assignTo(engineer);
    entry.assignee = engineer.name();
    std::cout << "Дефект назначен инженеру " << engineer.name() << "\n";
}

void FactoryApp::resolveDefect() {
    showDefects();
    if (defects_.empty()) return;
    DefectEntry& entry = defectAt(askIndex("Номер дефекта", static_cast<int>(defects_.size())));
    entry.report->resolve();
    entry.resolved = true;
    std::cout << "Дефект «" << entry.description << "» устранён\n";
}

void FactoryApp::labTestsMenu() {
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

void FactoryApp::showLabTests() {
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

void FactoryApp::createLabTest() {
    const std::string name = askText("Название испытания");
    const double minStrength = askNumber("Минимальная прочность");
    labTests_.push_back(LabEntry{name, minStrength, std::make_unique<LabTest>(minStrength)});
    std::cout << "Создано испытание №" << labTests_.size() << ": " << name << "\n";
}

void FactoryApp::addLabSample() {
    showLabTests();
    if (labTests_.empty()) return;
    LabEntry& entry = labAt(askIndex("Номер испытания", static_cast<int>(labTests_.size())));
    entry.test->addSample(askNumber("Значение образца"));
    std::cout << "Образец добавлен, среднее: " << formatNumber(entry.test->average()) << "\n";
}

void FactoryApp::rejectLabOutlier() {
    showLabTests();
    if (labTests_.empty()) return;
    LabEntry& entry = labAt(askIndex("Номер испытания", static_cast<int>(labTests_.size())));
    const bool rejected = entry.test->rejectOutlier(askNumber("Значение для проверки"));
    std::cout << (rejected ? "Выброс отклонён" : "Значение принято как образец") << "\n";
}
