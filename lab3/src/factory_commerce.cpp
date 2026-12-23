#include "factory_console.hpp"
#include "console_io.hpp"

using namespace cli;

void FactoryApp::commerceMenu() {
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

void FactoryApp::showSuppliers() {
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

void FactoryApp::rateSupplier() {
    showSuppliers();
    Supplier& supplier = supplierAt(askIndex("Номер поставщика", static_cast<int>(suppliers_.size())));
    supplier.rate(askNumber("Оценка (0..5)"));
    std::cout << "Рейтинг " << supplier.name() << ": "
              << formatNumber(supplier.rating(), 2) << "\n";
}

void FactoryApp::delaySupplier() {
    showSuppliers();
    Supplier& supplier = supplierAt(askIndex("Номер поставщика", static_cast<int>(suppliers_.size())));
    supplier.registerDelay();
    std::cout << "Опоздание зарегистрировано. Рейтинг " << supplier.name() << ": "
              << formatNumber(supplier.rating(), 2) << "\n";
}

void FactoryApp::showPurchases() {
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

void FactoryApp::createPurchase() {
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

void FactoryApp::payPurchase() {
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

void FactoryApp::receivePurchase() {
    showPurchases();
    if (purchases_.empty()) return;
    PurchaseEntry& entry = purchaseAt(askIndex("Номер закупки", static_cast<int>(purchases_.size())));
    Warehouse& warehouse = chooseWarehouse("На какой склад принять");
    entry.order->receive(warehouse);
    entry.received = true;
    std::cout << "Закупка принята на склад «" << warehouse.name() << "»; остаток материала: "
              << warehouse.stockOf(materialAt(entry.materialNumber).code()) << "\n";
}

void FactoryApp::showCustomers() {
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

void FactoryApp::showSales() {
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

void FactoryApp::createSale() {
    showCustomers();
    const int customerNumber = askIndex("Номер клиента", static_cast<int>(customers_.size()));
    auto order = std::make_unique<SalesOrder>(customerAt(customerNumber));
    sales_.push_back(SalesEntry{std::move(order), customerNumber, nullptr, false});
    std::cout << "Создан заказ клиента №" << sales_.size() << "\n";
}

void FactoryApp::addSaleItem() {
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

void FactoryApp::makeSaleInvoice() {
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

void FactoryApp::paySaleInvoice() {
    showSales();
    if (sales_.empty()) return;
    SalesEntry& entry = saleAt(askIndex("Номер заказа", static_cast<int>(sales_.size())));
    if (!entry.invoice) throw InvalidOrderStateException("сначала выставьте счёт");
    entry.invoice->settle(customerAt(entry.customerNumber).account(), accountAt(1));
    std::cout << "Счёт оплачен. Счёт клиента: "
              << formatNumber(customerAt(entry.customerNumber).account().balance())
              << ", основной счёт: " << formatNumber(accountAt(1).balance()) << "\n";
}

void FactoryApp::fulfilSale() {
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

void FactoryApp::deliveryMenu() {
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

void FactoryApp::showTrucks() {
    std::cout << "\nГрузовики:\n";
    for (std::size_t index = 0; index < trucks_.size(); ++index) {
        const TruckEntry& entry = trucks_[index];
        std::cout << "  " << (index + 1) << ". " << entry.plate
                  << " | грузоподъёмность " << formatNumber(entry.maxLoad)
                  << " | свободно " << formatNumber(entry.truck->freeCapacity())
                  << " | рейсов " << entry.trips << "\n";
    }
}

void FactoryApp::loadTruck() {
    showTrucks();
    TruckEntry& entry = truckAt(askIndex("Номер грузовика", static_cast<int>(trucks_.size())));
    showMaterials();
    const Material& material = materialAt(askIndex("Номер материала", static_cast<int>(materials_.size())));
    entry.truck->loadCargo(material, askInt("Количество единиц"));
    std::cout << "Загружено в " << entry.plate << ". Свободно: "
              << formatNumber(entry.truck->freeCapacity()) << "\n";
}

void FactoryApp::unloadTruck() {
    showTrucks();
    TruckEntry& entry = truckAt(askIndex("Номер грузовика", static_cast<int>(trucks_.size())));
    entry.truck->unload();
    std::cout << "Грузовик " << entry.plate << " разгружен\n";
}

void FactoryApp::completeTruckTrip() {
    showTrucks();
    TruckEntry& entry = truckAt(askIndex("Номер грузовика", static_cast<int>(trucks_.size())));
    const bool milestone = entry.truck->completeTrip();
    ++entry.trips;
    std::cout << "Рейс грузовика " << entry.plate << " завершён; всего рейсов: " << entry.trips;
    if (milestone) std::cout << " (юбилейный 50-й рейс!)";
    std::cout << "\n";
}

void FactoryApp::showDeliveries() {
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

void FactoryApp::createDelivery() {
    showTrucks();
    const int truckNumber = askIndex("Номер грузовика", static_cast<int>(trucks_.size()));
    const double distanceKm = askNumber("Расстояние, км");
    if (distanceKm <= 0) throw InvalidDataException("расстояние должно быть положительным");
    auto delivery = std::make_unique<Delivery>(*truckAt(truckNumber).truck, distanceKm);
    deliveries_.push_back(DeliveryEntry{std::move(delivery), truckNumber, distanceKm, "", false});
    std::cout << "Создан рейс доставки №" << deliveries_.size() << "\n";
}

void FactoryApp::setDeliveryRoute() {
    showDeliveries();
    if (deliveries_.empty()) return;
    const int number = askIndex("Номер рейса", static_cast<int>(deliveries_.size()));
    DeliveryEntry& entry = deliveryAt(number);
    const std::string destination = askText("Пункт назначения");
    entry.delivery->route(destination);
    entry.destination = destination;
    std::cout << "Маршрут рейса №" << number << ": " << destination << "\n";
}

void FactoryApp::departDelivery() {
    showDeliveries();
    if (deliveries_.empty()) return;
    DeliveryEntry& entry = deliveryAt(askIndex("Номер рейса", static_cast<int>(deliveries_.size())));
    entry.delivery->depart();
    entry.departed = true;
    std::cout << "Рейс отправлен в путь\n";
}

void FactoryApp::arriveDelivery() {
    showDeliveries();
    if (deliveries_.empty()) return;
    DeliveryEntry& entry = deliveryAt(askIndex("Номер рейса", static_cast<int>(deliveries_.size())));
    entry.delivery->arrive();
    entry.departed = false;
    std::cout << "Рейс завершён, грузовик " << truckAt(entry.truckNumber).plate << " разгружен\n";
}

void FactoryApp::deliveryCost() {
    showDeliveries();
    if (deliveries_.empty()) return;
    const DeliveryEntry& entry = deliveryAt(askIndex("Номер рейса", static_cast<int>(deliveries_.size())));
    const double pricePerKm = askNumber("Стоимость за километр");
    std::cout << "Стоимость рейса: " << formatNumber(entry.delivery->cost(pricePerKm)) << "\n";
}
