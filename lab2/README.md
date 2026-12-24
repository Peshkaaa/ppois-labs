# Лабораторная работа №2. Гостиница

Объектная модель гостиницы на C++17: номера и этажи, бронирование и заселение, счета и платежи, персонал, ресторан, парковка, конференц-залы, спа, отзывы и хозяйственная служба.

## Сборка и запуск

### Windows (Visual Studio 2022, через CMake-пресеты)

```powershell
cmake --preset windows-release
cmake --build --preset windows-release
.\build\bin\hotel.exe
```

Для отладочной сборки используйте пресеты `windows-debug`:

```powershell
cmake --preset windows-debug
cmake --build --preset windows-debug
.\build\bin\hotel.exe
```

### Универсально (CMake без пресетов)

```bash
cmake -S . -B build
cmake --build build
./build/bin/hotel
```

На Windows исполняемый файл находится в `build\bin\hotel.exe`, на Linux/macOS — в `build/bin/hotel`.

Без CMake: `g++ -std=c++17 -Iinclude src/*.cpp -o hotel` (Windows: `g++ -std=c++17 -Iinclude src/*.cpp -o hotel.exe`).

## Структура исходников

- `include/*.hpp` — header-only предметная модель гостиницы.
- `src/main.cpp` — точка входа и включение UTF-8 в консоли Windows.
- `src/console_io.hpp`, `src/console_io.cpp` — ввод, разбор сумм и форматирование времени.
- `src/hotel_console.hpp` — объявление класса `ConsoleApp` и состояние приложения.
- `src/console_core.cpp` — конструктор, цикл меню, демо-данные, поиск объектов и сводный отчёт.
- `src/console_frontdesk.cpp` — номера, гости, бронирования, счета и платежи.
- `src/console_services.cpp` — ресторан, рум-сервис, парковка, конференц-зал, спа и трансферы.
- `src/console_operations.cpp` — персонал, хозяйственная служба, отзывы, уведомления и жалобы.
- `tests/hotel_tests.cpp` — 30 автономных тестов предметной модели (собственный минимальный harness, без внешних зависимостей).

## Тесты

В `tests/hotel_tests.cpp` — 30 тестов на все заголовки предметной модели: денежные суммы и даты, номера и этажи, гости и лояльность, бронирования и заселение, счета и платежи, ресторан, парковка, конференц-зал, спа, отзывы, персонал, хозяйственная служба и отчёт о загрузке. Используется собственный минимальный тестовый harness без внешних зависимостей.

Тестовый исполняемый файл `hotel_tests` собирается вместе с проектом:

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

Вручную без CMake: `g++ -std=c++17 -Iinclude tests/hotel_tests.cpp -o hotel_tests`.

В CI тесты запускаются через `ctest` после smoke-теста консоли и перед статическим анализом `cppcheck`.

## Консольное управление

Программа работает в интерактивном режиме. При запуске загружается демонстрационное состояние (6 номеров, 3 гостя, персонал, меню ресторана, парковка, спа, склад и т. д.), после чего открывается главное меню:

| Пункт | Возможности |
|---|---|
| 1. Номера и тарифы | список номеров, поиск свободных на период, категории и сезонные тарифы, перевод в ремонт и возврат в работу |
| 2. Гости и лояльность | список гостей, регистрация нового гостя, предпочтения, начисление и списание баллов |
| 3. Бронирования | список броней, создание, подтверждение, заселение, выезд, отмена со штрафом |
| 4. Счета и платежи | счета, добавление позиций и проживания, оплата, депозит, возврат по платежу |
| 5. Ресторан и рум-сервис | меню и столики, посадка, заказ еды в занятый номер, закрепление официанта, чаевые |
| 6. Парковка, зал, спа и трансфер | парковка, бронирование конференц-зала, запись на спа, заказ и подтверждение трансферов |
| 7. Персонал и смены | сотрудники, начало и завершение смены, график, повышение оклада, бонусы, языки администратора |
| 8. Хозяйственная служба и склад | уборка и ремонт номеров, списание и пополнение расходников, забытые вещи |
| 9. Отзывы, уведомления и жалобы | отзывы, уведомления гостям, жалобы, эскалация и компенсации |
| 10. Отчёт и сводка | загрузка номерного фонда, статусы номеров, ожидаемая выручка и неоплаченные счета |
| 11. Изменить текущий день | сдвиг системной даты для проверки сезонных тарифов, штрафов и сроков |
| 0. Выход | завершение работы |

Ввод: целые числа, суммы в рублях (`150` или `150.50`) и ответы «да/нет». Некорректный ввод и ошибки предметной области перехватываются и выводятся сообщением, не завершая программу. На Windows консоль переключается в UTF-8, поэтому кириллица отображается корректно.

## Статистика

| Показатель | Значение | Требование |
|---|---|---|
| Классы (без исключений) | 55 | 50 |
| Поля | 177 | 150 |
| Поведения (без конструкторов и геттеров) | 198 | 100 |
| Ассоциации | 109 | 30 |
| Классы исключений | 15 | 12 |

## Сводная таблица

| Класс | Поля | Методы | Ассоциации |
|---|---|---|---|
| Address | 4 | 2 | — |
| Amenity | 2 | 2 | Money |
| Bed | 2 | 2 | — |
| CancellationPolicy | 2 | 2 | Date, Money |
| CheckInRecord | 3 | 2 | Date, KeyCard, Receptionist, Reservation, Room |
| CheckOutRecord | 3 | 4 | Date, Money, Reservation |
| CleaningTask | 3 | 2 | Housekeeper, Room |
| Complaint | 5 | 4 | Guest, Manager, Money |
| ConferenceBooking | 4 | 2 | ConferenceHall, DateRange, Guest, Money |
| ConferenceHall | 3 | 2 | Money |
| ContactInfo | 2 | 3 | — |
| Date | 1 | 5 | — |
| DateRange | 2 | 3 | Date |
| Deposit | 3 | 2 | Invoice, Money, Payment, Reservation |
| Employee | 5 | 5 | Date, Money |
| Floor | 2 | 4 | Room |
| Guest | 4 | 5 | LoyaltyCard, PassportData |
| Hotel | 7 | 11 | Address, CancellationPolicy, Date, DateRange, Floor, Guest, Money, Reservation, Room |
| Housekeeper | 2 | 3 | — |
| InventoryItem | 3 | 3 | — |
| Invoice | 5 | 8 | Guest, InvoiceItem, Money, Payment, TaxRule |
| InvoiceItem | 3 | 2 | Money |
| KeyCard | 4 | 4 | Date, DateRange, Room |
| LostItem | 4 | 3 | Date, Room |
| LoyaltyCard | 3 | 4 | — |
| MaintenanceRequest | 6 | 2 | Money, Room, Technician |
| Manager | 3 | 4 | Money |
| Menu | 2 | 4 | MenuItem, Money |
| MenuItem | 4 | 3 | Money, TaxRule |
| Money | 1 | 7 | — |
| Notification | 3 | 2 | Guest |
| OccupancyReport | 2 | 3 | Date, Hotel, Money, Reservation |
| Parking | 2 | 5 | Money, ParkingSpot |
| ParkingSpot | 3 | 3 | — |
| PassportData | 3 | 3 | Date |
| Payment | 4 | 2 | Money |
| Person | 4 | 4 | ContactInfo |
| PromoCode | 4 | 3 | Date, DateRange, Money |
| Receptionist | 2 | 3 | — |
| Refund | 3 | 2 | Money, Payment |
| Reservation | 6 | 8 | CancellationPolicy, Date, DateRange, Guest, Money, Room |
| Restaurant | 3 | 5 | Menu, Table |
| Review | 4 | 2 | Date, Guest |
| Room | 4 | 6 | Money, RoomType |
| RoomServiceOrder | 4 | 5 | InvoiceItem, MenuItem, Money, Room, Waiter |
| RoomType | 5 | 7 | Amenity, Bed, Money |
| SeasonalRate | 3 | 3 | Date, DateRange, Money |
| ShiftSchedule | 2 | 4 | Date, Employee |
| ShuttleTransfer | 4 | 3 | Guest, InvoiceItem, Money |
| SpaBooking | 3 | 3 | Guest, Money, SpaTreatment |
| SpaTreatment | 3 | 2 | Guest, Money |
| Table | 3 | 3 | — |
| TaxRule | 2 | 2 | Money |
| Technician | 2 | 2 | — |
| Waiter | 2 | 4 | Money |

## Описание классов

### Money

Денежная сумма в центах (`include/common.hpp`).

- Поля: `cents_`
- Методы: `add()`, `subtract()`, `multiply()`, `percentOf()`, `isZero()`, `isNegative()`, `format()`
- Ассоциации: —

### Date

День, пронумерованный от начала работы системы (`include/common.hpp`).

- Поля: `dayNumber_`
- Методы: `plusDays()`, `daysTo()`, `isBefore()`, `isAfter()`, `label()`
- Ассоциации: —

### DateRange

Период проживания или брони [start, end) (`include/common.hpp`).

- Поля: `start_`, `end_`
- Методы: `nights()`, `overlaps()`, `contains()`
- Ассоциации: Date

### Address

Адрес гостиницы (`include/common.hpp`).

- Поля: `street_`, `city_`, `country_`, `postalCode_`
- Методы: `formatted()`, `sameCity()`
- Ассоциации: —

### ContactInfo

Контактные данные человека (`include/common.hpp`).

- Поля: `phone_`, `email_`
- Методы: `emailDomain()`, `maskedPhone()`, `sameEmailDomain()`
- Ассоциации: —

### Person

Человек с именем и контактами (`include/people.hpp`).

- Поля: `firstName_`, `lastName_`, `age_`, `contact_`
- Методы: `fullName()`, `isAdult()`, `initials()`, `describe()`
- Ассоциации: ContactInfo

### PassportData

Паспортные данные гостя (`include/people.hpp`).

- Поля: `number_`, `country_`, `expiry_`
- Методы: `isExpiredOn()`, `ensureValidOn()`, `maskedNumber()`
- Ассоциации: Date

### LoyaltyCard

Карта лояльности с баллами и скидкой (`include/people.hpp`).

- Поля: `cardNumber_`, `points_`, `tier_`
- Методы: `earnPoints()`, `redeemPoints()`, `discountPercent()`, `tierName()`
- Ассоциации: —

### Guest (наследует `Person`)

Гость гостиницы (`include/people.hpp`).

- Поля: `guestId_`, `passport_`, `loyaltyCard_`, `preferences_`
- Методы: `addPreference()`, `hasPreference()`, `isVip()`, `earnPointsForStay()`, `describe()`
- Ассоциации: LoyaltyCard, PassportData

### Employee (наследует `Person`)

Сотрудник гостиницы (`include/people.hpp`).

- Поля: `employeeId_`, `position_`, `salary_`, `hireDate_`, `onDuty_`
- Методы: `raiseSalary()`, `startShift()`, `endShift()`, `daysEmployed()`, `describe()`
- Ассоциации: Date, Money

### Receptionist (наследует `Employee`)

Администратор стойки регистрации (`include/people.hpp`).

- Поля: `languages_`, `deskNumber_`
- Методы: `speaksLanguage()`, `addLanguage()`, `assignDesk()`
- Ассоциации: —

### Manager (наследует `Employee`)

Менеджер с подчинёнными и бюджетом на бонусы (`include/people.hpp`).

- Поля: `department_`, `bonusBudget_`, `subordinates_`
- Методы: `addSubordinate()`, `teamSize()`, `manages()`, `awardBonus()`
- Ассоциации: Money

### Amenity

Удобство номера (завтрак, Wi-Fi, ...) (`include/rooms.hpp`).

- Поля: `name_`, `dailyCharge_`
- Методы: `chargeForNights()`, `describe()`
- Ассоциации: Money

### Bed

Кровать в номере (`include/rooms.hpp`).

- Поля: `kind_`, `capacity_`
- Методы: `fitsGuests()`, `kindName()`
- Ассоциации: —

### RoomType

Категория номера (`include/rooms.hpp`).

- Поля: `name_`, `capacity_`, `baseRate_`, `beds_`, `amenities_`
- Методы: `addBed()`, `addAmenity()`, `totalBedCapacity()`, `amenitiesDailyCost()`, `hasAmenity()`, `canHost()`, `nightlyRate()`
- Ассоциации: Amenity, Bed, Money

### Room

Гостиничный номер (`include/rooms.hpp`).

- Поля: `number_`, `floor_`, `type_`, `status_`
- Методы: `isAvailable()`, `occupy()`, `release()`, `markAvailable()`, `sendToMaintenance()`, `statusName()`
- Ассоциации: Money, RoomType

### Floor

Этаж с номерами (`include/rooms.hpp`).

- Поля: `number_`, `rooms_`
- Методы: `addRoom()`, `findRoom()`, `availableRooms()`, `occupiedCount()`
- Ассоциации: Room

### KeyCard

Электронный ключ от номера (`include/rooms.hpp`).

- Поля: `cardId_`, `room_`, `validity_`, `active_`
- Методы: `isValidOn()`, `opens()`, `deactivate()`, `extend()`
- Ассоциации: Date, DateRange, Room

### CancellationPolicy

Правила отмены брони (`include/booking.hpp`).

- Поля: `freeCancelDays_`, `penaltyPercent_`
- Методы: `isFreeCancel()`, `penaltyFor()`
- Ассоциации: Date, Money

### PromoCode

Промокод на скидку (`include/booking.hpp`).

- Поля: `code_`, `discountPercent_`, `validity_`, `usesLeft_`
- Методы: `isValidOn()`, `discountFor()`, `redeem()`
- Ассоциации: Date, DateRange, Money

### SeasonalRate

Сезонная надбавка к тарифу (`include/booking.hpp`).

- Поля: `name_`, `period_`, `multiplierPercent_`
- Методы: `appliesOn()`, `adjust()`, `applyIfActive()`
- Ассоциации: Date, DateRange, Money

### Reservation

Бронирование номера (`include/booking.hpp`).

- Поля: `id_`, `guest_`, `room_`, `stay_`, `status_`, `guestCount_`
- Методы: `confirm()`, `checkIn()`, `checkOut()`, `cancel()`, `totalCost()`, `isActive()`, `overlapsWith()`, `statusName()`
- Ассоциации: CancellationPolicy, Date, DateRange, Guest, Money, Room

### CheckInRecord

Запись о заселении (`include/booking.hpp`).

- Поля: `reservation_`, `receptionist_`, `date_`
- Методы: `verifyDocuments()`, `performCheckIn()`
- Ассоциации: Date, KeyCard, Receptionist, Reservation, Room

### CheckOutRecord

Запись о выселении (`include/booking.hpp`).

- Поля: `reservation_`, `date_`, `extraCharges_`
- Методы: `addExtraCharge()`, `finalAmount()`, `wasLate()`, `performCheckOut()`
- Ассоциации: Date, Money, Reservation

### TaxRule

Налоговое правило (`include/billing.hpp`).

- Поля: `name_`, `ratePercent_`
- Методы: `taxFor()`, `withTax()`
- Ассоциации: Money

### InvoiceItem

Строка счёта (`include/billing.hpp`).

- Поля: `description_`, `unitPrice_`, `quantity_`
- Методы: `total()`, `increaseQuantity()`
- Ассоциации: Money

### Payment

Платёж по счёту (`include/billing.hpp`).

- Поля: `paymentId_`, `amount_`, `method_`, `paid_`
- Методы: `process()`, `methodName()`
- Ассоциации: Money

### Invoice

Счёт гостю (`include/billing.hpp`).

- Поля: `invoiceId_`, `guest_`, `items_`, `payments_`, `taxRule_`
- Методы: `addItem()`, `subtotal()`, `taxAmount()`, `total()`, `addPayment()`, `paidAmount()`, `balanceDue()`, `isSettled()`
- Ассоциации: Guest, InvoiceItem, Money, Payment, TaxRule

### Deposit

Депозит по брони (`include/billing.hpp`).

- Поля: `reservation_`, `amount_`, `held_`
- Методы: `applyToInvoice()`, `release()`
- Ассоциации: Invoice, Money, Payment, Reservation

### Refund

Возврат платежа (`include/billing.hpp`).

- Поля: `payment_`, `amount_`, `reason_`
- Методы: `isFull()`, `remainder()`
- Ассоциации: Money, Payment

### ShiftSchedule

График смен сотрудников (`include/hotel.hpp`).

- Поля: `maxShifts_`, `days_`
- Методы: `assign()`, `shiftsOf()`, `isWorking()`, `cancel()`
- Ассоциации: Date, Employee

### Hotel

Гостиница: этажи, гости, брони (`include/hotel.hpp`).

- Поля: `name_`, `address_`, `policy_`, `floors_`, `guests_`, `reservations_`, `nextReservationId_`
- Методы: `addFloor()`, `registerGuest()`, `findGuest()`, `allRooms()`, `findRoom()`, `isRoomFree()`, `findFreeRoom()`, `book()`, `findReservation()`, `cancelReservation()`, `roomCount()`
- Ассоциации: Address, CancellationPolicy, Date, DateRange, Floor, Guest, Money, Reservation, Room

### OccupancyReport

Отчёт о загрузке гостиницы (`include/hotel.hpp`).

- Поля: `hotel_`, `date_`
- Методы: `bookedRooms()`, `occupancyPercent()`, `expectedRevenue()`
- Ассоциации: Date, Hotel, Money, Reservation

### MenuItem

Блюдо в меню ресторана (`include/dining.hpp`).

- Поля: `name_`, `price_`, `category_`, `available_`
- Методы: `markUnavailable()`, `markAvailable()`, `priceWithTax()`
- Ассоциации: Money, TaxRule

### Menu

Меню ресторана (`include/dining.hpp`).

- Поля: `title_`, `items_`
- Методы: `addItem()`, `findItem()`, `availableItems()`, `averagePrice()`
- Ассоциации: MenuItem, Money

### Table

Столик в ресторане (`include/dining.hpp`).

- Поля: `number_`, `seats_`, `reserved_`
- Методы: `fits()`, `reserve()`, `release()`
- Ассоциации: —

### Restaurant

Ресторан гостиницы (`include/dining.hpp`).

- Поля: `name_`, `menu_`, `tables_`
- Методы: `addTable()`, `seatParty()`, `releaseTable()`, `freeTableCount()`, `largestTable()`
- Ассоциации: Menu, Table

### Waiter (наследует `Employee`)

Официант (`include/dining.hpp`).

- Поля: `assignedTables_`, `tips_`
- Методы: `assignTable()`, `addTip()`, `servesTable()`, `calculatePay()`
- Ассоциации: Money

### RoomServiceOrder

Заказ еды в номер (`include/dining.hpp`).

- Поля: `room_`, `items_`, `waiter_`, `delivered_`
- Методы: `addItem()`, `total()`, `assignWaiter()`, `deliver()`, `toInvoiceItem()`
- Ассоциации: InvoiceItem, MenuItem, Money, Room, Waiter

### ParkingSpot

Парковочное место (`include/facilities.hpp`).

- Поля: `number_`, `occupied_`, `plate_`
- Методы: `isFree()`, `park()`, `leave()`
- Ассоциации: —

### Parking

Парковка гостиницы (`include/facilities.hpp`).

- Поля: `spots_`, `dailyFee_`
- Методы: `addSpot()`, `freeSpots()`, `parkCar()`, `feeForDays()`, `releaseSpot()`
- Ассоциации: Money, ParkingSpot

### ConferenceHall

Конференц-зал (`include/facilities.hpp`).

- Поля: `name_`, `capacity_`, `hourlyRate_`
- Методы: `fits()`, `costForHours()`
- Ассоциации: Money

### ConferenceBooking

Бронирование конференц-зала (`include/facilities.hpp`).

- Поля: `hall_`, `organizer_`, `period_`, `attendees_`
- Методы: `totalCost()`, `conflictsWith()`
- Ассоциации: ConferenceHall, DateRange, Guest, Money

### SpaTreatment

Спа-процедура (`include/facilities.hpp`).

- Поля: `name_`, `durationMinutes_`, `price_`
- Методы: `priceForGuest()`, `endMinute()`
- Ассоциации: Guest, Money

### SpaBooking

Запись на спа-процедуру (`include/facilities.hpp`).

- Поля: `treatment_`, `guest_`, `startMinute_`
- Методы: `endMinute()`, `overlaps()`, `cost()`
- Ассоциации: Guest, Money, SpaTreatment

### ShuttleTransfer

Трансфер из аэропорта (`include/facilities.hpp`).

- Поля: `guest_`, `destination_`, `price_`, `confirmed_`
- Методы: `confirm()`, `cancel()`, `toInvoiceItem()`
- Ассоциации: Guest, InvoiceItem, Money

### Review

Отзыв гостя (`include/feedback.hpp`).

- Поля: `guest_`, `rating_`, `text_`, `date_`
- Методы: `isPositive()`, `summary()`
- Ассоциации: Date, Guest

### Notification

Уведомление гостю (`include/feedback.hpp`).

- Поля: `recipient_`, `message_`, `sent_`
- Методы: `send()`, `preview()`
- Ассоциации: Guest

### Complaint

Жалоба гостя (`include/feedback.hpp`).

- Поля: `guest_`, `description_`, `resolved_`, `compensation_`, `manager_`
- Методы: `isOpen()`, `needsEscalation()`, `escalateTo()`, `resolve()`
- Ассоциации: Guest, Manager, Money

### InventoryItem

Расходный материал (мыло, полотенца, ...) (`include/housekeeping.hpp`).

- Поля: `name_`, `quantity_`, `minimumLevel_`
- Методы: `consume()`, `restock()`, `needsRestock()`
- Ассоциации: —

### Housekeeper (наследует `Employee`)

Горничная (`include/housekeeping.hpp`).

- Поля: `assignedFloor_`, `tasksDone_`
- Методы: `assignFloor()`, `recordCompletedTask()`, `isAssignedTo()`
- Ассоциации: —

### CleaningTask

Задача на уборку номера (`include/housekeeping.hpp`).

- Поля: `room_`, `housekeeper_`, `done_`
- Методы: `reassign()`, `complete()`
- Ассоциации: Housekeeper, Room

### Technician (наследует `Employee`)

Техник по обслуживанию (`include/housekeeping.hpp`).

- Поля: `specialty_`, `requestsClosed_`
- Методы: `canHandle()`, `recordClosedRequest()`
- Ассоциации: —

### MaintenanceRequest

Заявка на ремонт (`include/housekeeping.hpp`).

- Поля: `id_`, `room_`, `description_`, `technician_`, `resolved_`, `cost_`
- Методы: `assign()`, `resolve()`
- Ассоциации: Money, Room, Technician

### LostItem

Забытая вещь (`include/housekeeping.hpp`).

- Поля: `description_`, `foundInRoom_`, `foundDate_`, `claimed_`
- Методы: `claim()`, `daysStored()`, `isExpired()`
- Ассоциации: Date, Room

## Исключения

Все наследуются от `HotelException` (сам он наследует `std::runtime_error`), файл `include/exceptions.hpp`.

| Исключение | Когда возникает |
|---|---|
| HotelException | базовое исключение системы |
| InvalidDataException | некорректные входные данные |
| InvalidDateRangeException | неверный диапазон дат |
| RoomNotAvailableException | номер недоступен |
| RoomNotFoundException | номер не найден |
| ReservationNotFoundException | бронь не найдена |
| GuestNotFoundException | гость не найден |
| InsufficientFundsException | недостаточно средств или бюджета |
| InvalidPaymentException | некорректная оплата, возврат или депозит |
| CapacityExceededException | превышена вместимость номера, столика или зала |
| InvalidStatusTransitionException | недопустимое изменение состояния |
| CancellationNotAllowedException | бронь нельзя отменить |
| InvalidPromoCodeException | промокод недействителен |
| EmployeeNotAvailableException | сотрудник недоступен или превышен лимит смен |
| ExpiredDocumentException | истёк срок действия документа |
