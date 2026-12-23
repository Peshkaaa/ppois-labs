#include <iostream>
#include "management.hpp"

int main() {
    const int year = 2026;
    try {
        // Персонал и обучение
        Worker worker("Иванов", 1, 1000, 2);
        Engineer engineer("Петров", 2, 1500, "mechanics");
        TrainingCourse cnc("cnc", 40, 3);
        cnc.certify(worker, 40, year);

        Shift day("дневная", 8, 16);
        ShiftSchedule schedule;
        schedule.addShift(day);
        schedule.scheduleEmployee(worker, day);

        // Склады и материалы
        Material steel("ST", "Сталь", 5, 2);
        Product gear("GR", "Шестерня", 40);
        Warehouse raw("Сырьё", 10, 100);
        Warehouse ready("Готовая продукция", 10, 100);

        BankAccount company("NL01", 100000), supplierAcc("NL02", 0), customerAcc("NL03", 50000);
        Supplier supplier("МеталлТорг", supplierAcc);
        PurchaseOrder purchase(supplier, steel, 500);
        purchase.pay(company);
        purchase.receive(raw);

        // Производство
        CncMachine machine("CNC-1", 5);
        machine.loadProgram("G01 X10");
        ProductionLine line("Линия 1");
        line.install(machine);
        line.start();

        BillOfMaterials bom(gear);
        bom.addLine(BomLine(steel, 3));
        ProductionOrder order(bom, 100);
        order.launch(raw);
        ProductBatch batch = order.produce(line, worker, year);

        // Контроль качества
        QualityStandard standard("ISO-9001", 0.05);
        QualityInspector inspector(engineer);
        inspector.inspect(batch, standard, 2);
        batch.ship(ready);

        // Продажа
        Customer customer("АвтоПром", customerAcc);
        SalesOrder sale(customer);
        sale.addItem(OrderItem(gear, 50));
        Invoice invoice = sale.makeInvoice(0.21);
        invoice.settle(customer.account(), company);
        sale.fulfil(ready, invoice);

        // Обслуживание и зарплата
        SparePart bearing("BRG-7", 4, 30);
        MaintenanceTicket ticket(machine);
        ticket.assignEngineer(engineer);
        ticket.usePart(bearing, 2);
        double repair = ticket.close();

        Payroll payroll;
        payroll.enroll(worker);
        payroll.enroll(engineer);
        BankAccount salaries("NL04", 0);
        payroll.payAll(company, salaries);

        NotificationCenter center;
        center.checkStock(ReorderRule(steel, 300, 500), raw);

        std::cout << "Произведено: " << order.progress() << "%\n"
                  << "На складе шестерён: " << ready.stockOf("GR") << "\n"
                  << "Стоимость ремонта: " << repair << "\n"
                  << "Фонд зарплаты: " << payroll.fund() << "\n"
                  << "Баланс завода: " << company.balance() << "\n";
        for (const auto& message : center.readAll()) std::cout << message << "\n";

        // Демонстрация обработки ошибки
        AccessCard card(worker);
        card.enter("лаборатория");
    } catch (const FactoryException& e) {
        std::cout << "Ошибка: " << e.what() << "\n";
    }
    return 0;
}
