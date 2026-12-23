#pragma once
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "management.hpp"

class FactoryApp {
    struct AccountEntry {
        std::string label;
        std::string iban;
        std::unique_ptr<BankAccount> account;
    };
    struct SupplierEntry {
        std::unique_ptr<Supplier> supplier;
        int accountNumber = 0;
    };
    struct CustomerEntry {
        std::unique_ptr<Customer> customer;
        int accountNumber = 0;
    };
    struct CardEntry {
        std::unique_ptr<AccessCard> card;
        std::string owner;
        bool blocked = false;
    };
    struct TicketEntry {
        std::unique_ptr<MaintenanceTicket> ticket;
        int machineNumber = 0;
        std::string issue;
        bool closed = false;
        double cost = 0;
    };
    struct OrderEntry {
        std::unique_ptr<ProductionOrder> order;
        int bomNumber = 0;
        bool launched = false;
    };
    struct BatchEntry {
        std::unique_ptr<ProductBatch> batch;
        bool approved = false;
        bool shipped = false;
    };
    struct DefectEntry {
        std::unique_ptr<DefectReport> report;
        std::string description;
        int severity = 1;
        bool resolved = false;
        std::string assignee;
    };
    struct LabEntry {
        std::string name;
        double minStrength = 0;
        std::unique_ptr<LabTest> test;
    };
    struct PurchaseEntry {
        std::unique_ptr<PurchaseOrder> order;
        int supplierNumber = 0;
        int materialNumber = 0;
        int quantity = 0;
        bool paid = false;
        bool received = false;
    };
    struct SalesEntry {
        std::unique_ptr<SalesOrder> order;
        int customerNumber = 0;
        std::unique_ptr<Invoice> invoice;
        bool fulfilled = false;
    };
    struct TruckEntry {
        std::unique_ptr<Truck> truck;
        std::string plate;
        double maxLoad = 0;
        int trips = 0;
    };
    struct DeliveryEntry {
        std::unique_ptr<Delivery> delivery;
        int truckNumber = 0;
        double distanceKm = 0;
        std::string destination;
        bool departed = false;
    };
    struct IncidentEntry {
        std::unique_ptr<Incident> incident;
        int severity = 1;
        bool investigated = false;
    };

public:
    FactoryApp();
    void run();

private:
    // --- Ядро приложения, демо-данные и вспомогательные ссылки ---
    void seed();
    Material& materialAt(int number);
    Product& productAt(int number);
    Shift& shiftAt(int number);
    Machine& machineAt(int number);
    SparePart& sparePartAt(int number);
    ProductionLine& lineAt(int number);
    BillOfMaterials& bomAt(int number);
    OrderEntry& orderAt(int number);
    BatchEntry& batchAt(int number);
    QualityStandard& standardAt(int number);
    DefectEntry& defectAt(int number);
    LabEntry& labAt(int number);
    PurchaseEntry& purchaseAt(int number);
    SalesEntry& saleAt(int number);
    TruckEntry& truckAt(int number);
    DeliveryEntry& deliveryAt(int number);
    TicketEntry& ticketAt(int number);
    CardEntry& cardAt(int number);
    IncidentEntry& incidentAt(int number);
    BankAccount& accountAt(int number);
    Supplier& supplierAt(int number);
    SupplierEntry& supplierAtEntry(int number);
    Customer& customerAt(int number);
    ProtectiveGear& gearAt(int number);
    Employee& findEmployee(int id);
    Worker& workerById(int id);
    Engineer& engineerById(int id);
    Warehouse& chooseWarehouse(const std::string& prompt);
    void printMainMenu();
    void showReport();
    void changeYear();

    // --- Персонал, пропуска, склады и инвентаризация ---
    void staffMenu();
    void showEmployees();
    void hireWorker();
    void hireEngineer();
    void trainEmployee();
    void checkEmployeeSkill();
    void raiseEmployeeSalary();
    void showShifts();
    void addShift();
    void scheduleEmployee();
    void showEmployeeHours();
    void accessCardsMenu();
    void showCards();
    void issueCard();
    void grantCardZone();
    void blockCard();
    void checkCardEntry();
    void warehouseMenu();
    void showWarehouseStock();
    void showMaterials();
    void repriceMaterial();
    void storeMaterial();
    void withdrawMaterial();
    void transferMaterial();
    void checkReorderRule();
    void createAudit();
    void recordAuditCount();
    void showAuditDiscrepancies();
    void signAudit();
    void checkAuditAge();

    // --- Оборудование, ремонт, линии, заказы и партии ---
    void equipmentMenu();
    void showMachines();
    void addSensorToMachine();
    void operateMachine();
    void breakDownMachine();
    void restoreMachine();
    void showSpareParts();
    void replenishSparePart();
    void consumeSparePart();
    void showTickets();
    void createTicket();
    void assignTicketEngineer();
    void useTicketPart();
    void closeTicket();
    void recordDowntime();
    void showMachineAvailability();
    void ageMachines();
    void productionMenu();
    void showLines();
    void createLine();
    void installMachineOnLine();
    void startLine();
    void stopLine();
    void showBoms();
    void createBom();
    void showProducts();
    void addBomLine();
    void showOrders();
    void createOrder();
    void launchOrder();
    void produceOrder();
    void showBatches();
    void showPlan();
    void showWorkshop();
    void evacuateWorkshop();

    // --- Качество, дефекты и лаборатория ---
    void qualityMenu();
    void showStandards();
    void createStandard();
    void tightenStandard();
    void publishStandardRevision();
    void inspectBatch();
    void reworkBatch();
    void shipBatch();
    void showDefects();
    void createDefect();
    void escalateDefect();
    void assignDefect();
    void resolveDefect();
    void labTestsMenu();
    void showLabTests();
    void createLabTest();
    void addLabSample();
    void rejectLabOutlier();

    // --- Поставщики, закупки, продажи, счета и доставка ---
    void commerceMenu();
    void showSuppliers();
    void rateSupplier();
    void delaySupplier();
    void showPurchases();
    void createPurchase();
    void payPurchase();
    void receivePurchase();
    void showCustomers();
    void showSales();
    void createSale();
    void addSaleItem();
    void makeSaleInvoice();
    void paySaleInvoice();
    void fulfilSale();
    void deliveryMenu();
    void showTrucks();
    void loadTruck();
    void unloadTruck();
    void completeTruckTrip();
    void showDeliveries();
    void createDelivery();
    void setDeliveryRoute();
    void departDelivery();
    void arriveDelivery();
    void deliveryCost();

    // --- Финансы, бюджет, энергия, охрана труда и уведомления ---
    void financeMenu();
    void showAccounts();
    void depositAccount();
    void transferAccounts();
    void freezeAccount();
    void showPayroll();
    void enrollPayroll();
    void payPayroll();
    void registerPayrollPayment();
    void showBudget();
    void allocateBudget();
    void spendBudget();
    void reallocateBudget();
    void closeBudget();
    void calculateFullCost();
    void calculateProfit();
    void showEnergy();
    void consumeEnergy();
    void registerPeakEnergy();
    void resetEnergy();
    void safetyMenu();
    void showGears();
    void admitEmployee();
    void replaceGear();
    void addGear();
    void signBriefing();
    void showIncidents();
    void createIncident();
    void investigateIncident();
    void showNotifications();
    void publishNotification();

    int currentYear_;
    int nextEmployeeId_;
    Warehouse raw_;
    Warehouse ready_;
    ProductionPlan plan_;
    CostCalculator cost_;
    EnergyMeter energy_;
    SafetyBriefing briefing_;
    Workshop workshop_;

    Payroll payroll_;
    Budget budget_;
    ShiftSchedule schedule_;
    SafetyService safetyService_;
    NotificationCenter center_;
    DowntimeLog downtime_;
    bool budgetClosed_ = false;

    std::vector<AccountEntry> accounts_;
    std::vector<SupplierEntry> suppliers_;
    std::vector<CustomerEntry> customers_;
    std::vector<std::unique_ptr<Material>> materials_;
    std::vector<std::unique_ptr<Product>> products_;
    std::vector<std::unique_ptr<Employee>> employees_;
    std::vector<std::unique_ptr<Shift>> shifts_;
    std::vector<CardEntry> cards_;
    std::vector<std::unique_ptr<Machine>> machines_;
    std::vector<std::unique_ptr<SparePart>> spareParts_;
    std::vector<TicketEntry> tickets_;
    std::vector<std::unique_ptr<ProductionLine>> lines_;
    std::vector<std::unique_ptr<BillOfMaterials>> boms_;
    std::vector<OrderEntry> orders_;
    std::vector<BatchEntry> batches_;
    std::vector<std::unique_ptr<QualityStandard>> standards_;
    std::unique_ptr<QualityInspector> inspector_;
    std::vector<DefectEntry> defects_;
    std::vector<LabEntry> labTests_;
    std::vector<PurchaseEntry> purchases_;
    std::vector<SalesEntry> sales_;
    std::vector<TruckEntry> trucks_;
    std::vector<DeliveryEntry> deliveries_;
    std::unique_ptr<InventoryAudit> audit_;
    std::vector<std::unique_ptr<ProtectiveGear>> gears_;
    std::vector<IncidentEntry> incidents_;
    std::vector<std::string> budgetItems_;
    std::vector<int> payrollEmployeeIds_;
};
