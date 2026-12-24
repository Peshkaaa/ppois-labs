# Лабораторная работа №3. Система управления заводом

Объектная модель завода на C++17: персонал, склады, оборудование, производство, качество, закупки и продажи, финансы и охрана труда.

## Сборка и запуск

```bash
cmake -S . -B build
cmake --build build
./build/bin/factory
```

На Windows с Visual Studio 2022:

```powershell
cmake --preset windows-release
cmake --build --preset windows-release
.\build\bin\factory.exe
```

Для отладочной сборки используйте пресеты `windows-debug`.

Без CMake: `g++ -std=c++17 -Iinclude src/*.cpp -o factory`

## Структура исходников

- `include/*.hpp` — header-only предметная модель завода.
- `src/main.cpp` — точка входа и включение UTF-8 в консоли Windows.
- `src/console_io.hpp`, `src/console_io.cpp` — ввод, разбор чисел, форматирование и доступ по индексу.
- `src/factory_console.hpp` — объявление класса `FactoryApp`, вспомогательные структуры и состояние приложения.
- `src/factory_core.cpp` — конструктор, цикл меню, демо-данные, поиск объектов и сводный отчёт.
- `src/factory_staff_warehouse.cpp` — персонал, обучение, смены, пропуска, склады и инвентаризация.
- `src/factory_shopfloor.cpp` — оборудование, ремонт, простои, производственные линии, заказы и партии.
- `src/factory_quality.cpp` — стандарты, контроль партий, дефекты и лабораторные испытания.
- `src/factory_commerce.cpp` — поставщики, закупки, продажи, счета и доставка.
- `src/factory_finance_safety.cpp` — счета, зарплата, бюджет, энергия, охрана труда и уведомления.
- `tests/factory_tests.cpp` — 30 автономных тестов предметной модели (собственный минимальный harness, без внешних зависимостей).

## Тесты

В `tests/factory_tests.cpp` — 30 тестов на все заголовки предметной модели: сертификаты и обучение, персонал и смены, пропуска, материалы и склады, станки и датчики, ремонт и простои, спецификации и производственные заказы, партии, качество и лаборатория, закупки, продажи, счета и доставка, бюджет, энергетика, охрана труда и уведомления. Используется собственный минимальный тестовый harness без внешних зависимостей.

Тестовый исполняемый файл `factory_tests` собирается вместе с проектом:

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

На Windows с многоконфигурационным генератором Visual Studio:

```powershell
cmake --preset windows-release
cmake --build --preset windows-release
ctest --test-dir build -C Release --output-on-failure
```

Вручную без CMake: `g++ -std=c++17 -Iinclude tests/factory_tests.cpp -o factory_tests`.

В CI тесты запускаются через `ctest` после smoke-теста консоли и перед статическим анализом `cppcheck`.

## Интерактивная консоль

Программа запускает консольный интерфейс `FactoryApp` с демонстрационным набором данных: сотрудники и смены, пропуска, склады, станки и датчики, линии и спецификации, заказы и партии, стандарты качества, закупки, продажи, счета, бюджет, СИЗ и уведомления. Все изменения сохраняются в памяти до выхода; некорректные действия перехватываются и выводятся понятным сообщением.

Пункты главного меню:

1. Персонал, обучение и пропуска — приём рабочих и инженеров, сертификация, оклады, смены и график, пропуска и доступ в зоны.
2. Склады, материалы и инвентаризация — остатки, цены, приход/расход, перемещение, правило пополнения, акт инвентаризации.
3. Оборудование, ремонт и простои — станки, датчики, работа и поломки, запчасти, заявки на ремонт, доступность.
4. Производство — линии, спецификации, производственные заказы, выпуск партий, план и цех.
5. Качество и лаборатория — стандарты, контроль и доработка партий, дефекты, лабораторные испытания.
6. Закупки, продажи и доставка — поставщики, закупки, счета и отгрузка клиентам, грузовики и рейсы.
7. Финансы, бюджет и энергия — счета, зарплатная ведомость, бюджет, себестоимость и прибыль, счётчик электроэнергии.
8. Охрана труда и уведомления — СИЗ, инструктаж, происшествия и центр уведомлений.
9. Отчёт и сводка — итоговые показатели завода за текущий год.
10. Изменить текущий год.
0. Выход (также корректно завершается при EOF на входе).

Для корректного вывода кириллицы в консоли Windows `main()` включает кодовую страницу UTF-8 (`SetConsoleOutputCP`/`SetConsoleCP`), а MSVC собирает проект с `/utf-8`.

## Статистика

| Показатель | Значение | Требование |
|---|---|---|
| Классы (без исключений) | 51 | 50 |
| Поля | 160 | 150 |
| Поведения (без конструкторов и геттеров) | 176 | 100 |
| Ассоциации | 67 | 30 |
| Классы исключений | 14 | 12 |

## Сводная таблица

| Класс | Поля | Методы | Ассоциации |
|---|---|---|---|
| Certificate | 2 | 2 | — |
| Employee | 5 | 4 | Certificate |
| Worker | 3 | 4 | — |
| Engineer | 2 | 3 | — |
| Shift | 4 | 4 | Employee |
| ShiftSchedule | 1 | 3 | Employee, Shift |
| TrainingCourse | 3 | 1 | Certificate, Employee |
| AccessCard | 3 | 3 | Employee |
| Material | 5 | 4 | — |
| Product | 4 | 2 | — |
| StorageCell | 3 | 4 | — |
| Warehouse | 3 | 5 | StorageCell |
| ReorderRule | 3 | 1 | Material, Warehouse |
| InventoryAudit | 3 | 4 | Material, Warehouse |
| Sensor | 4 | 4 | — |
| Machine | 8 | 8 | Worker, Sensor |
| CncMachine | 2 | 3 | — |
| IndustrialRobot | 2 | 3 | — |
| SparePart | 4 | 3 | — |
| MaintenanceTicket | 5 | 4 | Engineer, Machine, SparePart |
| DowntimeLog | 1 | 3 | Machine |
| BomLine | 2 | 3 | Material, Warehouse |
| BillOfMaterials | 2 | 3 | Product, Warehouse, BomLine |
| ProductionLine | 4 | 6 | Worker, Machine |
| ProductBatch | 5 | 6 | Product, Warehouse |
| ProductionOrder | 4 | 3 | Worker, Warehouse, BillOfMaterials, ProductionLine, ProductBatch |
| ProductionPlan | 2 | 3 | ProductionOrder |
| Workshop | 4 | 6 | Worker, ProductionLine |
| QualityStandard | 3 | 3 | ProductBatch |
| DefectReport | 4 | 4 | Engineer |
| QualityInspector | 2 | 1 | Employee, ProductBatch, QualityStandard |
| LabTest | 3 | 4 | — |
| BankAccount | 3 | 4 | — |
| Supplier | 4 | 3 | BankAccount |
| PurchaseOrder | 5 | 3 | Material, Warehouse, BankAccount, Supplier |
| Customer | 4 | 4 | BankAccount |
| OrderItem | 2 | 3 | Product, Warehouse |
| Invoice | 4 | 3 | BankAccount |
| SalesOrder | 3 | 4 | Warehouse, Customer, OrderItem, Invoice |
| Truck | 4 | 4 | Material |
| Delivery | 4 | 4 | Truck |
| Payroll | 2 | 4 | Employee, BankAccount |
| Budget | 3 | 5 | — |
| CostCalculator | 1 | 2 | BillOfMaterials, SalesOrder |
| EnergyMeter | 3 | 4 | — |
| ProtectiveGear | 3 | 2 | — |
| SafetyBriefing | 2 | 2 | Employee, ProtectiveGear |
| Incident | 3 | 3 | Workshop |
| SafetyService | 1 | 2 | Workshop, Incident |
| Notification | 3 | 3 | — |
| NotificationCenter | 1 | 3 | Warehouse, ReorderRule, Notification |

## Описание классов

### Certificate

Квалификационный сертификат сотрудника (`include/hr.hpp`).

- Поля: `skill_`, `expiryYear_`
- Методы: `isValidIn()`, `prolong()`
- Ассоциации: —

### Employee

Сотрудник завода (`include/hr.hpp`).

- Поля: `name_`, `id_`, `baseSalary_`, `certificates_`, `hireYear_`
- Методы: `addCertificate()`, `hasSkill()`, `raiseSalary()`, `experienceYears()`
- Ассоциации: Certificate

### Worker

Рабочий производственной линии (`include/hr.hpp`). Наследует `Employee`.

- Поля: `unitsProduced_`, `bonusPerUnit_`, `fatigue_`
- Методы: `registerOutput()`, `rest()`, `isExhausted()`, `calculatePay()`
- Ассоциации: —

### Engineer

Инженер (`include/hr.hpp`). Наследует `Employee`.

- Поля: `specialization_`, `solvedIncidents_`
- Методы: `canService()`, `closeIncident()`, `calculatePay()`
- Ассоциации: —

### Shift

Рабочая смена (`include/hr.hpp`).

- Поля: `title_`, `startHour_`, `endHour_`, `members_`
- Методы: `contains()`, `assign()`, `overlaps()`, `duration()`
- Ассоциации: Employee

### ShiftSchedule

График смен (`include/hr.hpp`).

- Поля: `shifts_`
- Методы: `addShift()`, `scheduleEmployee()`, `hoursFor()`
- Ассоциации: Employee, Shift

### TrainingCourse

Учебный курс (`include/hr.hpp`).

- Поля: `skill_`, `requiredHours_`, `validityYears_`
- Методы: `certify()`
- Ассоциации: Certificate, Employee

### AccessCard

Пропуск на территорию (`include/hr.hpp`).

- Поля: `owner_`, `zones_`, `blocked_`
- Методы: `grant()`, `block()`, `enter()`
- Ассоциации: Employee

### Material

Сырьё или материал (`include/warehouse.hpp`).

- Поля: `code_`, `title_`, `unitPrice_`, `unitWeight_`, `measureUnit_`
- Методы: `costOf()`, `weightOf()`, `reprice()`, `describe()`
- Ассоциации: —

### Product

Готовое изделие (`include/warehouse.hpp`).

- Поля: `sku_`, `title_`, `basePrice_`, `warrantyMonths_`
- Методы: `priceFor()`, `isUnderWarranty()`
- Ассоциации: —

### StorageCell

Ячейка хранения (`include/warehouse.hpp`).

- Поля: `itemCode_`, `quantity_`, `capacity_`
- Методы: `quantityOf()`, `freeSpaceFor()`, `put()`, `take()`
- Ассоциации: —

### Warehouse

Склад (`include/warehouse.hpp`).

- Поля: `name_`, `cells_`, `operations_`
- Методы: `stockOf()`, `store()`, `withdraw()`, `transferTo()`, `needsAudit()`
- Ассоциации: StorageCell

### ReorderRule

Правило минимального остатка (`include/warehouse.hpp`).

- Поля: `material_`, `minimum_`, `batch_`
- Методы: `quantityToOrder()`
- Ассоциации: Material, Warehouse

### InventoryAudit

Инвентаризация (`include/warehouse.hpp`).

- Поля: `counted_`, `year_`, `auditor_`
- Методы: `recordCount()`, `discrepancy()`, `isOutdated()`, `sign()`
- Ассоциации: Material, Warehouse

### Sensor

Датчик оборудования (`include/equipment.hpp`).

- Поля: `type_`, `value_`, `limit_`, `alarmCount_`
- Методы: `read()`, `isCritical()`, `loadPercent()`, `registerAlarm()`
- Ассоциации: —

### Machine

Станок (`include/equipment.hpp`).

- Поля: `serial_`, `requiredSkill_`, `hoursSinceService_`, `serviceInterval_`, `broken_`, `sensors_`, `purchaseCost_`, `ageYears_`
- Методы: `attachSensor()`, `hasCriticalReadings()`, `operate()`, `breakDown()`, `restore()`, `unitsPerHour()`, `passYear()`, `depreciatedValue()`
- Ассоциации: Worker, Sensor

### CncMachine

Станок с ЧПУ (`include/equipment.hpp`). Наследует `Machine`.

- Поля: `program_`, `axes_`
- Методы: `loadProgram()`, `isReady()`, `unitsPerHour()`
- Ассоциации: —

### IndustrialRobot

Промышленный робот (`include/equipment.hpp`). Наследует `Machine`.

- Поля: `payload_`, `cageClosed_`
- Методы: `closeCage()`, `lift()`, `unitsPerHour()`
- Ассоциации: —

### SparePart

Запасная часть (`include/equipment.hpp`).

- Поля: `partNumber_`, `inStock_`, `price_`, `minStock_`
- Методы: `consume()`, `replenish()`, `needsRestock()`
- Ассоциации: —

### MaintenanceTicket

Заявка на техобслуживание (`include/equipment.hpp`).

- Поля: `machine_`, `engineer_`, `partsCost_`, `closed_`, `issue_`
- Методы: `assignEngineer()`, `usePart()`, `close()`, `describeIssue()`
- Ассоциации: Engineer, Machine, SparePart

### DowntimeLog

Учёт простоев (`include/equipment.hpp`).

- Поля: `records_`
- Методы: `record()`, `totalFor()`, `availability()`
- Ассоциации: Machine

### BomLine

Строка спецификации изделия (`include/production.hpp`).

- Поля: `material_`, `perUnit_`
- Методы: `reserveFrom()`, `isAvailable()`, `cost()`
- Ассоциации: Material, Warehouse

### BillOfMaterials

Спецификация (состав изделия) (`include/production.hpp`).

- Поля: `product_`, `lines_`
- Методы: `addLine()`, `unitCost()`, `consume()`
- Ассоциации: Product, Warehouse, BomLine

### ProductionLine

Производственная линия (`include/production.hpp`).

- Поля: `name_`, `machines_`, `running_`, `stopCount_`
- Методы: `install()`, `start()`, `emergencyStop()`, `throughput()`, `runFor()`, `isUnstable()`
- Ассоциации: Worker, Machine

### ProductBatch

Партия продукции (`include/production.hpp`).

- Поля: `product_`, `size_`, `defects_`, `approved_`, `reworked_`
- Методы: `goodUnits()`, `markDefects()`, `defectRate()`, `approve()`, `ship()`, `rework()`
- Ассоциации: Product, Warehouse

### ProductionOrder

Производственный заказ (`include/production.hpp`).

- Поля: `bom_`, `planned_`, `produced_`, `started_`
- Методы: `launch()`, `produce()`, `progress()`
- Ассоциации: Worker, Warehouse, BillOfMaterials, ProductionLine, ProductBatch

### ProductionPlan

Производственный план (`include/production.hpp`).

- Поля: `orders_`, `month_`
- Методы: `include()`, `completion()`, `isFulfilled()`
- Ассоциации: ProductionOrder

### Workshop

Цех (`include/production.hpp`).

- Поля: `title_`, `lines_`, `staff_`, `areaM2_`
- Методы: `addLine()`, `hire()`, `hourlyCapacity()`, `evacuate()`, `exhaustedCount()`, `capacityPerSquareMeter()`
- Ассоциации: Worker, ProductionLine

### QualityStandard

Стандарт качества (`include/quality.hpp`).

- Поля: `code_`, `maxDefectRate_`, `revision_`
- Методы: `isSatisfiedBy()`, `tighten()`, `publishRevision()`
- Ассоциации: ProductBatch

### DefectReport

Отчёт о дефекте (`include/quality.hpp`).

- Поля: `description_`, `severity_`, `resolved_`, `assignee_`
- Методы: `resolve()`, `blocksRelease()`, `escalate()`, `assignTo()`
- Ассоциации: Engineer

### QualityInspector

Контролёр качества (`include/quality.hpp`).

- Поля: `person_`, `inspections_`
- Методы: `inspect()`
- Ассоциации: Employee, ProductBatch, QualityStandard

### LabTest

Лабораторное испытание образца (`include/quality.hpp`).

- Поля: `minStrength_`, `samples_`, `rejected_`
- Методы: `addSample()`, `average()`, `passed()`, `rejectOutlier()`
- Ассоциации: —

### BankAccount

Банковский счёт (`include/commerce.hpp`).

- Поля: `iban_`, `balance_`, `frozen_`
- Методы: `deposit()`, `transferTo()`, `freeze()`, `ensureActive()`
- Ассоциации: —

### Supplier

Поставщик (`include/commerce.hpp`).

- Поля: `name_`, `account_`, `rating_`, `lateDeliveries_`
- Методы: `rate()`, `isReliable()`, `registerDelay()`
- Ассоциации: BankAccount

### PurchaseOrder

Заказ на закупку (`include/commerce.hpp`).

- Поля: `supplier_`, `material_`, `quantity_`, `paid_`, `received_`
- Методы: `total()`, `pay()`, `receive()`
- Ассоциации: Material, Warehouse, BankAccount, Supplier

### Customer

Клиент завода (`include/commerce.hpp`).

- Поля: `name_`, `account_`, `completedOrders_`, `totalSpent_`
- Методы: `registerPurchase()`, `discount()`, `addSpending()`, `isVip()`
- Ассоциации: BankAccount

### OrderItem

Позиция заказа клиента (`include/commerce.hpp`).

- Поля: `product_`, `quantity_`
- Методы: `subtotal()`, `release()`, `canBeReleased()`
- Ассоциации: Product, Warehouse

### Invoice

Счёт на оплату (`include/commerce.hpp`).

- Поля: `amount_`, `vatRate_`, `paid_`, `overdueDays_`
- Методы: `totalWithVat()`, `settle()`, `penalty()`
- Ассоциации: BankAccount

### SalesOrder

Заказ клиента (`include/commerce.hpp`).

- Поля: `customer_`, `items_`, `fulfilled_`
- Методы: `addItem()`, `total()`, `makeInvoice()`, `fulfil()`
- Ассоциации: Warehouse, Customer, OrderItem, Invoice

### Truck

Грузовик для доставки (`include/commerce.hpp`).

- Поля: `plate_`, `maxLoad_`, `load_`, `trips_`
- Методы: `loadCargo()`, `unload()`, `freeCapacity()`, `completeTrip()`
- Ассоциации: Material

### Delivery

Рейс доставки (`include/commerce.hpp`).

- Поля: `truck_`, `distanceKm_`, `departed_`, `destination_`
- Методы: `depart()`, `cost()`, `arrive()`, `route()`
- Ассоциации: Truck

### Payroll

Ведомость заработной платы (`include/management.hpp`).

- Поля: `staff_`, `paidTotal_`
- Методы: `enroll()`, `fund()`, `payAll()`, `registerPayment()`
- Ассоциации: Employee, BankAccount

### Budget

Бюджет по статьям (`include/management.hpp`).

- Поля: `limits_`, `spent_`, `closed_`
- Методы: `allocate()`, `remaining()`, `spend()`, `close()`, `reallocate()`
- Ассоциации: —

### CostCalculator

Расчёт себестоимости и прибыли (`include/management.hpp`).

- Поля: `overheadRate_`
- Методы: `fullCost()`, `profit()`
- Ассоциации: BillOfMaterials, SalesOrder

### EnergyMeter

Счётчик электроэнергии (`include/management.hpp`).

- Поля: `kwh_`, `tariff_`, `peakKwh_`
- Методы: `consume()`, `bill()`, `resetPeriod()`, `registerPeak()`
- Ассоциации: —

### ProtectiveGear

Средство индивидуальной защиты (`include/management.hpp`).

- Поля: `kind_`, `wearLeft_`, `replacements_`
- Методы: `use()`, `replace()`
- Ассоциации: —

### SafetyBriefing

Инструктаж по технике безопасности (`include/management.hpp`).

- Поля: `attendees_`, `topic_`
- Методы: `sign()`, `admit()`
- Ассоциации: Employee, ProtectiveGear

### Incident

Происшествие на производстве (`include/management.hpp`).

- Поля: `place_`, `severity_`, `investigated_`
- Методы: `requiresEvacuation()`, `happenedIn()`, `investigate()`
- Ассоциации: Workshop

### SafetyService

Служба безопасности труда (`include/management.hpp`).

- Поля: `journal_`
- Методы: `handle()`, `incidentsIn()`
- Ассоциации: Workshop, Incident

### Notification

Уведомление (`include/management.hpp`).

- Поля: `text_`, `read_`, `priority_`
- Методы: `open()`, `isUnread()`, `raisePriority()`
- Ассоциации: —

### NotificationCenter

Центр уведомлений (`include/management.hpp`).

- Поля: `inbox_`
- Методы: `publish()`, `checkStock()`, `readAll()`
- Ассоциации: Warehouse, ReorderRule, Notification

## Исключения

Все наследуются от `FactoryException` (сам он наследует `std::runtime_error`), файл `include/exceptions.hpp`.

| Исключение | Когда возникает |
|---|---|
| FactoryException | базовое исключение системы |
| InvalidDataException | некорректные входные данные |
| InsufficientFundsException | недостаточно денег или превышен бюджет |
| InsufficientStockException | не хватает запаса на складе |
| StorageOverflowException | нет места на складе или перегруз |
| MachineUnavailableException | станок или линия недоступны |
| MaintenanceRequiredException | требуется техобслуживание |
| UnqualifiedWorkerException | у сотрудника нет нужной квалификации |
| ShiftConflictException | конфликт смен |
| InvalidOrderStateException | недопустимое состояние заказа, счёта или рейса |
| QualityCheckFailedException | партия не прошла контроль качества |
| AccessDeniedException | нет доступа в зону |
| SafetyViolationException | нарушение техники безопасности |
| ItemNotFoundException | объект не найден |
