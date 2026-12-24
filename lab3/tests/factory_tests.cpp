#include <cmath>
#include <exception>
#include <iostream>
#include <string>
#include <vector>

#include "commerce.hpp"
#include "equipment.hpp"
#include "exceptions.hpp"
#include "hr.hpp"
#include "management.hpp"
#include "production.hpp"
#include "quality.hpp"
#include "warehouse.hpp"

namespace {

struct TestCase {
    const char* name;
    void (*run)();
};

std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

int g_failures = 0;

struct Registrar {
    Registrar(const char* name, void (*run)()) { registry().push_back({name, run}); }
};

void fail(const char* file, int line, const std::string& message) {
    ++g_failures;
    std::cerr << "FAIL " << file << ":" << line << ": " << message << '\n';
}

#define TEST_CASE(name)                                      \
    static void name();                                      \
    static Registrar reg_##name(#name, &name);               \
    static void name()

#define CHECK(condition)                                                         \
    do {                                                                         \
        if (!(condition)) fail(__FILE__, __LINE__, "CHECK(" #condition ")");     \
    } while (false)

#define CHECK_NEAR(actual, expected)                                             \
    do {                                                                         \
        if (std::fabs((actual) - (expected)) > 1e-9)                             \
            fail(__FILE__, __LINE__, "CHECK_NEAR(" #actual ", " #expected ")"); \
    } while (false)

#define CHECK_THROWS(expression, ExceptionType)                                  \
    do {                                                                         \
        bool caught = false;                                                     \
        try {                                                                    \
            expression;                                                          \
        } catch (const ExceptionType&) {                                         \
            caught = true;                                                       \
        } catch (...) {                                                          \
        }                                                                        \
        if (!caught)                                                             \
            fail(__FILE__, __LINE__, "expected " #ExceptionType " from " #expression); \
    } while (false)

TEST_CASE(certificateAndTrainingCourse) {
    Certificate cert("cnc", 2025);
    CHECK(cert.skill() == "cnc");
    CHECK(cert.isValidIn(2024));
    CHECK(cert.isValidIn(2025));
    CHECK(!cert.isValidIn(2026));
    cert.prolong(2);
    CHECK(cert.isValidIn(2027));
    CHECK(!cert.isValidIn(2028));
    CHECK_THROWS(cert.prolong(0), InvalidDataException);
    CHECK_THROWS(cert.prolong(-1), InvalidDataException);

    TrainingCourse course("cnc", 40, 2);
    Employee employee("Ivan", 1, 1000.0);
    CHECK(!course.certify(employee, 39, 2024));
    CHECK(!employee.hasSkill("cnc", 2024));
    CHECK(course.certify(employee, 40, 2024));
    CHECK(employee.hasSkill("cnc", 2024));
    CHECK(employee.hasSkill("cnc", 2026));
    CHECK(!employee.hasSkill("cnc", 2027));
    CHECK(!employee.hasSkill("mechanics", 2024));
}

TEST_CASE(employeeSkillsAndSalary) {
    Employee employee("Ivan", 1, 1000.0);
    CHECK(employee.name() == "Ivan");
    CHECK(employee.id() == 1);
    CHECK_NEAR(employee.salary(), 1000.0);
    CHECK_NEAR(employee.calculatePay(), 1000.0);
    employee.addCertificate(Certificate("mechanics", 2030));
    CHECK(employee.hasSkill("mechanics", 2030));
    CHECK(!employee.hasSkill("mechanics", 2031));
    employee.raiseSalary(10.0);
    CHECK_NEAR(employee.salary(), 1100.0);
    CHECK_THROWS(employee.raiseSalary(0.0), InvalidDataException);
    CHECK_THROWS(employee.raiseSalary(101.0), InvalidDataException);
    CHECK(employee.experienceYears(2025) == 5);
    CHECK(employee.experienceYears(2020) == 0);
    CHECK(employee.experienceYears(2010) == 0);
    CHECK_THROWS(Employee("", 1, 1000.0), InvalidDataException);
    CHECK_THROWS(Employee("Ivan", 1, -1.0), InvalidDataException);
    Employee unpaid("Petr", 2, 0.0);
    CHECK_NEAR(unpaid.calculatePay(), 0.0);
}

TEST_CASE(workerOutputAndFatigue) {
    Worker worker("Petr", 2, 1000.0, 20.0);
    CHECK_NEAR(worker.calculatePay(), 1000.0);
    CHECK(!worker.isExhausted());
    worker.registerOutput(10);
    CHECK_NEAR(worker.calculatePay(), 1200.0);
    CHECK(!worker.isExhausted());
    worker.registerOutput(200);
    CHECK(worker.isExhausted());
    CHECK_NEAR(worker.calculatePay(), 5200.0);
    worker.rest();
    CHECK(!worker.isExhausted());
    CHECK_NEAR(worker.calculatePay(), 5200.0);
    CHECK_THROWS(worker.registerOutput(0), InvalidDataException);
    CHECK_THROWS(worker.registerOutput(-5), InvalidDataException);
}

TEST_CASE(engineerAndPayroll) {
    Engineer engineer("Anna", 3, 2000.0, "mechanics");
    CHECK(engineer.canService("mechanics"));
    CHECK(!engineer.canService("electrical"));
    CHECK_NEAR(engineer.calculatePay(), 2000.0);
    engineer.closeIncident();
    CHECK_NEAR(engineer.calculatePay(), 2100.0);
    engineer.closeIncident();
    CHECK_NEAR(engineer.calculatePay(), 2200.0);

    Worker worker("Petr", 4, 1000.0, 20.0);
    worker.registerOutput(10);
    Employee base("Boris", 5, 500.0);
    Payroll payroll;
    CHECK_NEAR(payroll.fund(), 0.0);
    payroll.enroll(engineer);
    payroll.enroll(worker);
    payroll.enroll(base);
    CHECK_NEAR(payroll.fund(), 3900.0);
    payroll.registerPayment();
    CHECK_NEAR(payroll.fund(), 3900.0);

    BankAccount company("COMPANY", 10000.0);
    BankAccount salaryAccount("SALARY", 0.0);
    payroll.payAll(company, salaryAccount);
    CHECK_NEAR(company.balance(), 6100.0);
    CHECK_NEAR(salaryAccount.balance(), 3900.0);
    CHECK(payroll.fund() > 0.0);
}

TEST_CASE(shiftsAndSchedule) {
    Employee ivan("Ivan", 1, 1000.0);
    Employee petr("Petr", 2, 1000.0);
    Shift morning("Morning", 8, 16);
    CHECK(morning.title() == "Morning");
    CHECK(morning.startHour() == 8);
    CHECK(morning.endHour() == 16);
    CHECK(morning.duration() == 8);
    CHECK(!morning.contains(ivan));
    morning.assign(ivan);
    CHECK(morning.contains(ivan));
    CHECK(!morning.contains(petr));
    CHECK_THROWS(morning.assign(ivan), ShiftConflictException);
    morning.assign(petr);
    CHECK(morning.overlaps(Shift("Late", 12, 20)));
    CHECK(!morning.overlaps(Shift("Evening", 16, 24)));
    CHECK(!Shift("Early", 0, 8).overlaps(morning));
    CHECK_THROWS(Shift("Bad", 8, 8), InvalidDataException);
    CHECK_THROWS(Shift("Bad", -1, 8), InvalidDataException);
    CHECK_THROWS(Shift("Bad", 8, 25), InvalidDataException);

    Shift first("First", 8, 12);
    Shift second("Second", 12, 16);
    Shift conflicting("Conflicting", 11, 15);
    ShiftSchedule schedule;
    schedule.addShift(first);
    schedule.addShift(second);
    schedule.addShift(conflicting);
    schedule.scheduleEmployee(ivan, first);
    CHECK(first.contains(ivan));
    CHECK(schedule.hoursFor(ivan) == 4);
    schedule.scheduleEmployee(ivan, second);
    CHECK(schedule.hoursFor(ivan) == 8);
    CHECK_THROWS(schedule.scheduleEmployee(ivan, conflicting), ShiftConflictException);
    CHECK(!conflicting.contains(ivan));
}

TEST_CASE(accessCard) {
    Employee employee("Ivan", 1, 1000.0);
    AccessCard card(employee);
    CHECK_THROWS(card.enter("A"), AccessDeniedException);
    card.grant("A");
    card.enter("A");
    CHECK_THROWS(card.enter("B"), AccessDeniedException);
    card.grant("B");
    card.enter("B");
    card.block();
    CHECK_THROWS(card.enter("A"), AccessDeniedException);
    CHECK_THROWS(card.enter("B"), AccessDeniedException);
}

TEST_CASE(materialAndProduct) {
    Material steel("M1", "Steel", 100.0, 2.5);
    CHECK(steel.code() == "M1");
    CHECK(steel.title() == "Steel");
    CHECK_NEAR(steel.costOf(4), 400.0);
    CHECK_NEAR(steel.weightOf(4), 10.0);
    CHECK(steel.describe(3).find("Steel") != std::string::npos);
    CHECK(steel.describe(3).find("3") != std::string::npos);
    steel.reprice(120.0);
    CHECK_NEAR(steel.costOf(4), 480.0);
    CHECK_THROWS(steel.reprice(-1.0), InvalidDataException);
    CHECK_THROWS(Material("", "Steel", 100.0, 1.0), InvalidDataException);
    CHECK_THROWS(Material("M1", "Steel", -1.0, 1.0), InvalidDataException);
    CHECK_THROWS(Material("M1", "Steel", 100.0, 0.0), InvalidDataException);

    Product bolt("SKU-1", "Bolt", 10.0);
    CHECK(bolt.sku() == "SKU-1");
    CHECK(bolt.title() == "Bolt");
    CHECK_NEAR(bolt.priceFor(10), 100.0);
    CHECK_NEAR(bolt.priceFor(99), 990.0);
    CHECK_NEAR(bolt.priceFor(100), 900.0);
    CHECK(bolt.isUnderWarranty(0));
    CHECK(bolt.isUnderWarranty(12));
    CHECK(!bolt.isUnderWarranty(13));
}

TEST_CASE(storageCell) {
    StorageCell cell(10);
    CHECK(cell.quantityOf("A") == 0);
    CHECK(cell.freeSpaceFor("A") == 10);
    CHECK(cell.put("A", 4) == 4);
    CHECK(cell.quantityOf("A") == 4);
    CHECK(cell.quantityOf("B") == 0);
    CHECK(cell.freeSpaceFor("A") == 6);
    CHECK(cell.freeSpaceFor("B") == 0);
    CHECK(cell.put("B", 3) == 0);
    CHECK(cell.put("A", 10) == 6);
    CHECK(cell.quantityOf("A") == 10);
    CHECK(cell.freeSpaceFor("A") == 0);
    CHECK(cell.put("A", 1) == 0);
    CHECK(cell.take("A", 3) == 3);
    CHECK(cell.quantityOf("A") == 7);
    CHECK(cell.take("B", 3) == 0);
    CHECK(cell.take("A", 100) == 7);
    CHECK(cell.quantityOf("A") == 0);
    CHECK(cell.freeSpaceFor("B") == 10);
    CHECK(cell.put("B", 5) == 5);
    CHECK(cell.quantityOf("B") == 5);
    CHECK(cell.quantityOf("A") == 0);
}

TEST_CASE(warehouseStorage) {
    Warehouse warehouse("Main", 2, 10);
    CHECK(warehouse.name() == "Main");
    CHECK(warehouse.stockOf("A") == 0);
    warehouse.store("A", 15);
    CHECK(warehouse.stockOf("A") == 15);
    warehouse.store("A", 5);
    CHECK(warehouse.stockOf("A") == 20);
    CHECK_THROWS(warehouse.store("A", 1), StorageOverflowException);
    CHECK_THROWS(warehouse.store("A", 0), InvalidDataException);
    CHECK_THROWS(warehouse.store("A", -1), InvalidDataException);
    warehouse.withdraw("A", 5);
    CHECK(warehouse.stockOf("A") == 15);
    CHECK_THROWS(warehouse.withdraw("B", 1), InsufficientStockException);
    CHECK_THROWS(warehouse.withdraw("A", 0), InvalidDataException);
    CHECK_THROWS(warehouse.withdraw("A", 100), InsufficientStockException);
    CHECK(warehouse.stockOf("A") == 15);

    Warehouse mixed("Mixed", 2, 10);
    mixed.store("A", 10);
    mixed.store("B", 10);
    CHECK(mixed.stockOf("A") == 10);
    CHECK(mixed.stockOf("B") == 10);
    CHECK_THROWS(mixed.store("B", 1), StorageOverflowException);
    mixed.withdraw("B", 10);
    CHECK(mixed.stockOf("B") == 0);
    mixed.store("C", 5);
    CHECK(mixed.stockOf("C") == 5);
    CHECK(mixed.stockOf("A") == 10);
}

TEST_CASE(warehouseTransferAndAudit) {
    Warehouse source("Source", 2, 10);
    Warehouse destination("Destination", 1, 5);
    source.store("A", 10);
    source.transferTo(destination, "A", 4);
    CHECK(source.stockOf("A") == 6);
    CHECK(destination.stockOf("A") == 4);
    destination.store("A", 1);
    CHECK(destination.stockOf("A") == 5);
    CHECK_THROWS(source.transferTo(destination, "A", 2), StorageOverflowException);
    CHECK(source.stockOf("A") == 6);
    CHECK(destination.stockOf("A") == 5);
    CHECK_THROWS(source.transferTo(destination, "B", 1), InsufficientStockException);
    CHECK_THROWS(source.transferTo(destination, "A", 0), InvalidDataException);
    CHECK(source.stockOf("A") == 6);

    Warehouse audited("Audit", 1, 10);
    for (int i = 1; i <= 200; ++i) {
        const bool due = audited.needsAudit();
        CHECK(due == (i == 100 || i == 200));
    }
}

TEST_CASE(reorderRuleAndAudit) {
    Material resin("M1", "Resin", 50.0, 1.0);
    Warehouse warehouse("Main", 1, 100);
    ReorderRule rule(resin, 10, 50);
    CHECK(rule.material().code() == "M1");
    CHECK(rule.quantityToOrder(warehouse) == 50);
    warehouse.store("M1", 5);
    CHECK(rule.quantityToOrder(warehouse) == 50);
    warehouse.store("M1", 5);
    CHECK(warehouse.stockOf("M1") == 10);
    CHECK(rule.quantityToOrder(warehouse) == 0);
    warehouse.store("M1", 5);
    CHECK(rule.quantityToOrder(warehouse) == 0);

    InventoryAudit audit(2025);
    audit.recordCount(resin, 13);
    CHECK(audit.discrepancy(warehouse, resin) == -2);
    CHECK(!audit.isOutdated(2025));
    CHECK(audit.isOutdated(2026));
    Material other("M2", "Glue", 10.0, 1.0);
    CHECK_THROWS(audit.discrepancy(warehouse, other), ItemNotFoundException);
    audit.sign("Ivan");
    CHECK_THROWS(audit.sign("Petr"), InvalidOrderStateException);
}

TEST_CASE(sensorAlarms) {
    Sensor sensor("temperature", 80.0);
    CHECK(!sensor.isCritical());
    CHECK_NEAR(sensor.loadPercent(), 0.0);
    sensor.read(40.0);
    CHECK(!sensor.isCritical());
    CHECK_NEAR(sensor.loadPercent(), 50.0);
    CHECK(!sensor.registerAlarm());
    sensor.read(80.0);
    CHECK(!sensor.isCritical());
    CHECK_NEAR(sensor.loadPercent(), 100.0);
    sensor.read(100.0);
    CHECK(sensor.isCritical());
    CHECK_NEAR(sensor.loadPercent(), 125.0);
    CHECK(!sensor.registerAlarm());
    CHECK(!sensor.registerAlarm());
    CHECK(sensor.registerAlarm());
}

TEST_CASE(machineOperation) {
    Machine machine("M-1", "cnc", 10);
    CHECK(machine.serial() == "M-1");
    CHECK(machine.unitsPerHour() == 10);
    CHECK_NEAR(machine.depreciatedValue(), 10000.0);
    Worker qualified("Ivan", 1, 1000.0, 0.0);
    qualified.addCertificate(Certificate("cnc", 2030));
    machine.operate(qualified, 4, 2025);
    machine.operate(qualified, 6, 2025);
    CHECK_THROWS(machine.operate(qualified, 1, 2025), MaintenanceRequiredException);
    machine.breakDown();
    CHECK_THROWS(machine.operate(qualified, 1, 2025), MachineUnavailableException);
    machine.restore();
    machine.operate(qualified, 10, 2025);

    Worker unqualified("Petr", 2, 1000.0, 0.0);
    CHECK_THROWS(machine.operate(unqualified, 1, 2025), UnqualifiedWorkerException);
    CHECK_THROWS(machine.operate(qualified, 1, 2031), UnqualifiedWorkerException);

    Sensor sensor("temperature", 50.0);
    sensor.read(100.0);
    machine.restore();
    machine.attachSensor(sensor);
    CHECK(machine.hasCriticalReadings());
    CHECK_THROWS(machine.operate(qualified, 1, 2025), MachineUnavailableException);

    Machine ageing("M-2", "cnc", 100);
    ageing.passYear();
    CHECK_NEAR(ageing.depreciatedValue(), 9000.0);
    for (int i = 0; i < 9; ++i) ageing.passYear();
    CHECK_NEAR(ageing.depreciatedValue(), 0.0);
    ageing.passYear();
    CHECK_NEAR(ageing.depreciatedValue(), 0.0);
}

TEST_CASE(cncAndRobot) {
    CncMachine cnc("CNC-1", 3);
    CHECK(cnc.serial() == "CNC-1");
    CHECK(cnc.unitsPerHour() == 15);
    CHECK(!cnc.isReady());
    CHECK_THROWS(cnc.loadProgram(""), InvalidDataException);
    cnc.loadProgram("part-1");
    CHECK(cnc.isReady());
    Sensor critical("vibration", 10.0);
    critical.read(20.0);
    cnc.attachSensor(critical);
    CHECK(!cnc.isReady());
    CncMachine working("CNC-2", 2);
    working.loadProgram("part-2");
    CHECK(working.unitsPerHour() == 10);
    Worker worker("Ivan", 1, 1000.0, 0.0);
    worker.addCertificate(Certificate("cnc", 2030));
    working.operate(worker, 150, 2025);
    CHECK_THROWS(working.operate(worker, 51, 2025), MaintenanceRequiredException);

    IndustrialRobot robot("R-1", 50.0);
    CHECK(robot.unitsPerHour() == 40);
    CHECK_THROWS(robot.lift(10.0), SafetyViolationException);
    robot.closeCage();
    robot.lift(50.0);
    CHECK_THROWS(robot.lift(50.1), MachineUnavailableException);
    Worker robotics("Petr", 2, 1000.0, 0.0);
    robotics.addCertificate(Certificate("robotics", 2030));
    robot.operate(robotics, 500, 2025);
    CHECK_THROWS(robot.operate(robotics, 1, 2025), MaintenanceRequiredException);
}

TEST_CASE(sparePartAndMaintenanceTicket) {
    SparePart part("P-1", 5, 100.0);
    CHECK(part.partNumber() == "P-1");
    CHECK(part.stock() == 5);
    CHECK_NEAR(part.price(), 100.0);
    CHECK(!part.needsRestock());
    CHECK_NEAR(part.consume(2), 200.0);
    CHECK(part.stock() == 3);
    CHECK_THROWS(part.consume(4), InsufficientStockException);
    part.replenish(2);
    CHECK(part.stock() == 5);
    CHECK_NEAR(part.consume(4), 400.0);
    CHECK(part.stock() == 1);
    CHECK(part.needsRestock());

    Machine machine("M-1", "cnc", 100);
    machine.breakDown();
    Engineer mechanic("Ivan", 1, 1000.0, "mechanics");
    Engineer electrician("Petr", 2, 1000.0, "electrical");
    MaintenanceTicket ticket(machine);
    CHECK(!ticket.isClosed());
    CHECK_THROWS(ticket.close(), InvalidOrderStateException);
    CHECK_THROWS(ticket.assignEngineer(electrician), UnqualifiedWorkerException);
    ticket.assignEngineer(mechanic);
    CHECK_THROWS(ticket.describeIssue(""), InvalidDataException);
    ticket.describeIssue("Broken spindle");
    ticket.usePart(part, 1);
    CHECK(part.stock() == 0);
    CHECK_NEAR(ticket.close(), 100.0);
    CHECK(ticket.isClosed());
    CHECK_NEAR(mechanic.calculatePay(), 1100.0);
    Worker qualified("Anna", 3, 1000.0, 0.0);
    qualified.addCertificate(Certificate("cnc", 2030));
    machine.operate(qualified, 1, 2025);
    CHECK_THROWS(ticket.close(), InvalidOrderStateException);
    CHECK_THROWS(ticket.usePart(part, 1), InsufficientStockException);
}

TEST_CASE(downtimeLog) {
    Machine first("M-1", "cnc", 100);
    Machine second("M-2", "cnc", 100);
    Machine unused("M-3", "cnc", 100);
    DowntimeLog log;
    log.record(first, 2);
    log.record(first, 3);
    log.record(second, 5);
    CHECK(log.totalFor(first) == 5);
    CHECK(log.totalFor(second) == 5);
    CHECK(log.totalFor(unused) == 0);
    CHECK_NEAR(log.availability(first, 20), 75.0);
    CHECK_NEAR(log.availability(second, 20), 75.0);
    CHECK_NEAR(log.availability(unused, 20), 100.0);
    CHECK_THROWS(log.record(first, 0), InvalidDataException);
    CHECK_THROWS(log.record(first, -1), InvalidDataException);
}

TEST_CASE(bomAndConsumption) {
    Material steel("M1", "Steel", 100.0, 2.0);
    Material paint("M2", "Paint", 200.0, 1.0);
    Product car("CAR", "Car", 5000.0);
    BomLine steelLine(steel, 4);
    BomLine paintLine(paint, 1);
    CHECK_NEAR(steelLine.cost(), 400.0);
    CHECK_NEAR(paintLine.cost(), 200.0);

    Warehouse stock("Main", 2, 100);
    stock.store("M1", 20);
    stock.store("M2", 5);
    CHECK(steelLine.isAvailable(stock, 5));
    CHECK(!steelLine.isAvailable(stock, 6));

    BillOfMaterials bom(car);
    CHECK(bom.product().sku() == "CAR");
    CHECK_NEAR(bom.unitCost(), 0.0);
    bom.addLine(steelLine);
    bom.addLine(paintLine);
    CHECK_NEAR(bom.unitCost(), 600.0);

    bom.consume(stock, 5);
    CHECK(stock.stockOf("M1") == 0);
    CHECK(stock.stockOf("M2") == 0);
    CHECK_THROWS(bom.consume(stock, 1), InsufficientStockException);

    Warehouse partial("Partial", 2, 100);
    partial.store("M1", 20);
    partial.store("M2", 4);
    CHECK_THROWS(bom.consume(partial, 5), InsufficientStockException);
    CHECK(partial.stockOf("M1") == 20);
    CHECK(partial.stockOf("M2") == 4);
}

TEST_CASE(productionLine) {
    ProductionLine empty("Empty");
    CHECK(empty.name() == "Empty");
    CHECK(empty.throughput() == 0);
    CHECK(!empty.isRunning());
    CHECK_THROWS(empty.start(), MachineUnavailableException);
    Worker worker("Ivan", 1, 1000.0, 0.0);
    worker.addCertificate(Certificate("cnc", 2030));
    CHECK_THROWS(empty.runFor(worker, 1, 2025), MachineUnavailableException);

    IndustrialRobot robot("R-1", 50.0);
    ProductionLine robotic("Robotic");
    robotic.install(robot);
    CHECK(robotic.throughput() == 40);

    Machine first("M-1", "cnc", 100);
    CncMachine second("CNC-1", 2);
    ProductionLine line("Line A");
    line.install(first);
    line.install(second);
    CHECK(line.throughput() == 10);
    CHECK(!line.isRunning());
    line.start();
    CHECK(line.isRunning());
    line.runFor(worker, 10, 2025);
    CHECK_THROWS(line.runFor(worker, 91, 2025), MaintenanceRequiredException);
    Worker unqualified("Petr", 2, 1000.0, 0.0);
    CHECK_THROWS(line.runFor(unqualified, 1, 2025), UnqualifiedWorkerException);
    line.emergencyStop();
    CHECK(!line.isRunning());
    CHECK_THROWS(line.runFor(worker, 1, 2025), MachineUnavailableException);

    ProductionLine unstable("Unstable");
    CHECK(!unstable.isUnstable());
    CHECK(!unstable.isUnstable());
    CHECK(!unstable.isUnstable());
    CHECK(unstable.isUnstable());
}

TEST_CASE(productionOrder) {
    Material steel("M1", "Steel", 100.0, 2.0);
    Product car("CAR", "Car", 5000.0);
    BillOfMaterials bom(car);
    bom.addLine(BomLine(steel, 4));
    Warehouse materials("Materials", 2, 100);
    materials.store("M1", 100);

    ProductionOrder order(bom, 10);
    CHECK(order.planned() == 10);
    CHECK(order.produced() == 0);
    CHECK_NEAR(order.progress(), 0.0);
    CHECK_THROWS(ProductionOrder(bom, 0), InvalidDataException);

    Machine machine("M-1", "cnc", 1000);
    ProductionLine line("Line");
    line.install(machine);
    line.start();
    Worker worker("Ivan", 1, 1000.0, 10.0);
    worker.addCertificate(Certificate("cnc", 2030));

    CHECK_THROWS(order.produce(line, worker, 2025), InvalidOrderStateException);
    order.launch(materials);
    CHECK(materials.stockOf("M1") == 60);
    CHECK_THROWS(order.launch(materials), InvalidOrderStateException);

    ProductBatch batch = order.produce(line, worker, 2025);
    CHECK(batch.product().sku() == "CAR");
    CHECK(batch.size() == 10);
    CHECK(batch.goodUnits() == 10);
    CHECK(order.produced() == 10);
    CHECK_NEAR(order.progress(), 100.0);
    CHECK_NEAR(worker.calculatePay(), 1100.0);
    CHECK_THROWS(order.produce(line, worker, 2025), InvalidOrderStateException);

    ProductionOrder tooLarge(bom, 100);
    CHECK_THROWS(tooLarge.launch(materials), InsufficientStockException);
    CHECK(tooLarge.produced() == 0);
    CHECK_NEAR(tooLarge.progress(), 0.0);
}

TEST_CASE(productBatchAndRework) {
    Product widget("SKU", "Widget", 100.0);
    ProductBatch batch(widget, 10);
    CHECK(batch.product().sku() == "SKU");
    CHECK(batch.size() == 10);
    CHECK(batch.defects() == 0);
    CHECK(batch.goodUnits() == 10);
    CHECK_NEAR(batch.defectRate(), 0.0);
    batch.markDefects(2);
    CHECK(batch.defects() == 2);
    CHECK(batch.goodUnits() == 8);
    CHECK_NEAR(batch.defectRate(), 0.2);
    CHECK_THROWS(batch.markDefects(-1), InvalidDataException);
    CHECK_THROWS(batch.markDefects(9), InvalidDataException);
    CHECK_THROWS(batch.rework(0), InvalidDataException);
    CHECK_THROWS(batch.rework(3), InvalidDataException);
    batch.rework(1);
    CHECK(batch.defects() == 1);
    CHECK(batch.goodUnits() == 9);
    CHECK_NEAR(batch.defectRate(), 0.1);

    Warehouse finished("Finished", 1, 100);
    CHECK_THROWS(batch.ship(finished), QualityCheckFailedException);
    batch.approve();
    batch.ship(finished);
    CHECK(finished.stockOf("SKU") == 9);
    CHECK_THROWS(batch.ship(finished), QualityCheckFailedException);
    CHECK(finished.stockOf("SKU") == 9);
}

TEST_CASE(productionPlanAndWorkshop) {
    Material steel("M1", "Steel", 100.0, 2.0);
    Product widget("SKU", "Widget", 100.0);
    BillOfMaterials bom(widget);
    bom.addLine(BomLine(steel, 4));
    Warehouse materials("Materials", 2, 100);
    materials.store("M1", 100);
    ProductionOrder first(bom, 10);
    ProductionOrder second(bom, 10);
    ProductionPlan plan(5);
    CHECK_NEAR(plan.completion(), 0.0);
    CHECK(!plan.isFulfilled());
    plan.include(first);
    CHECK_NEAR(plan.completion(), 0.0);
    plan.include(second);

    Machine machine("M-1", "cnc", 1000);
    ProductionLine line("Line");
    line.install(machine);
    line.start();
    Worker worker("Ivan", 1, 1000.0, 0.0);
    worker.addCertificate(Certificate("cnc", 2030));
    first.launch(materials);
    second.launch(materials);
    CHECK(materials.stockOf("M1") == 20);
    first.produce(line, worker, 2025);
    CHECK_NEAR(plan.completion(), 50.0);
    CHECK(!plan.isFulfilled());
    second.produce(line, worker, 2025);
    CHECK_NEAR(plan.completion(), 100.0);
    CHECK(plan.isFulfilled());

    Workshop workshop("Shop");
    workshop.addLine(line);
    CHECK(workshop.hourlyCapacity() == 10);
    CHECK_NEAR(workshop.capacityPerSquareMeter(), 0.01);
    CHECK(workshop.exhaustedCount() == 0);
    workshop.hire(worker);
    CHECK(workshop.exhaustedCount() == 0);
    Worker tired("Petr", 2, 1000.0, 0.0);
    tired.registerOutput(200);
    workshop.hire(tired);
    CHECK(workshop.exhaustedCount() == 1);
    CHECK(line.isRunning());
    workshop.evacuate();
    CHECK(!line.isRunning());
    Workshop empty("Empty");
    CHECK(empty.hourlyCapacity() == 0);
    CHECK_NEAR(empty.capacityPerSquareMeter(), 0.0);
}

TEST_CASE(qualityStandardAndDefectReport) {
    Product widget("SKU", "Widget", 100.0);
    ProductBatch batch(widget, 10);
    batch.markDefects(2);
    QualityStandard standard("Q1", 0.15);
    CHECK(standard.code() == "Q1");
    CHECK(!standard.isSatisfiedBy(batch));
    standard.tighten(0.5);
    CHECK(!standard.isSatisfiedBy(batch));
    standard.publishRevision(0.25);
    CHECK(standard.isSatisfiedBy(batch));
    standard.publishRevision(0.1);
    CHECK(!standard.isSatisfiedBy(batch));
    CHECK_THROWS(standard.tighten(0.0), InvalidDataException);
    CHECK_THROWS(standard.tighten(1.0), InvalidDataException);
    CHECK_THROWS(standard.tighten(-0.5), InvalidDataException);
    CHECK_THROWS(standard.publishRevision(-0.1), InvalidDataException);
    CHECK_THROWS(standard.publishRevision(1.1), InvalidDataException);

    Engineer engineer("Ivan", 1, 1000.0, "mechanics");
    DefectReport defect("crack", 3);
    CHECK(defect.blocksRelease());
    defect.escalate();
    CHECK(defect.blocksRelease());
    defect.escalate();
    defect.escalate();
    CHECK(defect.blocksRelease());
    defect.assignTo(engineer);
    defect.resolve();
    CHECK(!defect.blocksRelease());
    CHECK_THROWS(defect.assignTo(engineer), InvalidOrderStateException);

    DefectReport minor("scratch", 2);
    CHECK(!minor.blocksRelease());
    minor.escalate();
    CHECK(minor.blocksRelease());
    minor.resolve();
    CHECK(!minor.blocksRelease());
}

TEST_CASE(qualityInspectorAndLabTest) {
    Employee employee("Ivan", 1, 1000.0);
    QualityInspector inspector(employee);
    CHECK(inspector.inspectionCount() == 0);

    Product widget("SKU", "Widget", 100.0);
    ProductBatch good(widget, 10);
    QualityStandard standard("Q1", 0.2);
    inspector.inspect(good, standard, 1);
    CHECK(inspector.inspectionCount() == 1);
    CHECK(good.defects() == 1);
    Warehouse finished("Finished", 1, 100);
    good.ship(finished);
    CHECK(finished.stockOf("SKU") == 9);

    ProductBatch bad(widget, 10);
    QualityStandard strict("Q2", 0.1);
    CHECK_THROWS(inspector.inspect(bad, strict, 2), QualityCheckFailedException);
    CHECK(inspector.inspectionCount() == 2);
    CHECK(bad.defects() == 2);
    CHECK_THROWS(bad.ship(finished), QualityCheckFailedException);
    CHECK_THROWS(inspector.inspect(bad, strict, 9), InvalidDataException);
    CHECK(inspector.inspectionCount() == 2);

    LabTest lab(50.0);
    CHECK_THROWS(lab.average(), ItemNotFoundException);
    CHECK_THROWS(lab.passed(), ItemNotFoundException);
    lab.addSample(60.0);
    lab.addSample(40.0);
    CHECK_NEAR(lab.average(), 50.0);
    CHECK(lab.passed());
    LabTest strictLab(50.1);
    strictLab.addSample(50.0);
    CHECK(!strictLab.passed());
    CHECK(lab.rejectOutlier(0.0));
    CHECK(lab.rejectOutlier(-5.0));
    CHECK(!lab.rejectOutlier(55.0));
    CHECK_NEAR(lab.average(), 155.0 / 3.0);
    CHECK(lab.passed());
}

TEST_CASE(bankAccountAndInvoice) {
    BankAccount first("A", 1000.0);
    BankAccount second("B", 0.0);
    CHECK_NEAR(first.balance(), 1000.0);
    first.deposit(500.0);
    CHECK_NEAR(first.balance(), 1500.0);
    CHECK_THROWS(first.deposit(0.0), InvalidDataException);
    CHECK_THROWS(first.deposit(-1.0), InvalidDataException);
    first.transferTo(second, 500.0);
    CHECK_NEAR(first.balance(), 1000.0);
    CHECK_NEAR(second.balance(), 500.0);
    CHECK_THROWS(first.transferTo(second, 0.0), InvalidDataException);
    CHECK_THROWS(first.transferTo(second, 5000.0), InsufficientFundsException);
    CHECK_NEAR(first.balance(), 1000.0);
    second.freeze();
    CHECK_THROWS(second.ensureActive(), AccessDeniedException);
    CHECK_THROWS(first.transferTo(second, 100.0), AccessDeniedException);
    CHECK_THROWS(second.transferTo(first, 100.0), AccessDeniedException);
    CHECK_NEAR(first.balance(), 1000.0);
    CHECK_NEAR(second.balance(), 500.0);

    Invoice invoice(1000.0, 0.2);
    CHECK_NEAR(invoice.totalWithVat(), 1200.0);
    CHECK(!invoice.isPaid());
    CHECK_NEAR(invoice.penalty(10), 12.0);
    CHECK_NEAR(invoice.penalty(-5), 0.0);
    BankAccount company("COMPANY", 5000.0);
    BankAccount vendor("VENDOR", 0.0);
    BankAccount poor("POOR", 100.0);
    CHECK_THROWS(invoice.settle(poor, vendor), InsufficientFundsException);
    CHECK(!invoice.isPaid());
    invoice.settle(company, vendor);
    CHECK(invoice.isPaid());
    CHECK_NEAR(company.balance(), 3800.0);
    CHECK_NEAR(vendor.balance(), 1200.0);
    CHECK_NEAR(invoice.penalty(10), 0.0);
    CHECK_THROWS(invoice.settle(company, vendor), InvalidOrderStateException);
    CHECK_NEAR(company.balance(), 3800.0);
}

TEST_CASE(supplierAndPurchaseOrder) {
    BankAccount supplierAccount("SUPPLIER", 0.0);
    BankAccount companyAccount("COMPANY", 5000.0);
    Supplier supplier("Acme", supplierAccount);
    CHECK(supplier.name() == "Acme");
    CHECK_NEAR(supplier.rating(), 5.0);
    CHECK(supplier.lateDeliveries() == 0);
    CHECK(&supplier.account() == &supplierAccount);
    CHECK(supplier.isReliable());
    supplier.rate(3.0);
    CHECK_NEAR(supplier.rating(), 4.0);
    CHECK_THROWS(supplier.rate(6.0), InvalidDataException);
    CHECK_THROWS(supplier.rate(-1.0), InvalidDataException);
    supplier.registerDelay();
    CHECK(supplier.lateDeliveries() == 1);
    CHECK_NEAR(supplier.rating(), 3.5);
    CHECK(supplier.isReliable());
    supplier.registerDelay();
    CHECK_NEAR(supplier.rating(), 3.0);
    CHECK(!supplier.isReliable());

    Material steel("M1", "Steel", 100.0, 2.5);
    CHECK_THROWS(PurchaseOrder(supplier, steel, 10), InvalidDataException);

    BankAccount goodAccount("GOOD", 0.0);
    Supplier good("Good", goodAccount);
    PurchaseOrder order(good, steel, 10);
    CHECK_NEAR(order.total(), 1000.0);
    Warehouse warehouse("Main", 1, 100);
    CHECK_THROWS(order.receive(warehouse), InvalidOrderStateException);
    order.pay(companyAccount);
    CHECK_NEAR(companyAccount.balance(), 4000.0);
    CHECK_NEAR(goodAccount.balance(), 1000.0);
    CHECK_THROWS(order.pay(companyAccount), InvalidOrderStateException);
    CHECK_NEAR(companyAccount.balance(), 4000.0);
    order.receive(warehouse);
    CHECK(warehouse.stockOf("M1") == 10);
    CHECK_THROWS(order.receive(warehouse), InvalidOrderStateException);
}

TEST_CASE(customerAndSalesOrder) {
    BankAccount customerAccount("CUSTOMER", 5000.0);
    BankAccount factoryAccount("FACTORY", 0.0);
    Customer customer("Bob", customerAccount);
    CHECK(customer.name() == "Bob");
    CHECK(customer.completedOrders() == 0);
    CHECK_NEAR(customer.totalSpent(), 0.0);
    CHECK_NEAR(customer.discount(), 0.0);
    CHECK(&customer.account() == &customerAccount);
    CHECK(!customer.isVip());
    for (int i = 0; i < 4; ++i) customer.registerPurchase();
    CHECK(customer.completedOrders() == 4);
    CHECK_NEAR(customer.discount(), 0.0);
    customer.registerPurchase();
    CHECK(customer.completedOrders() == 5);
    CHECK_NEAR(customer.discount(), 0.05);
    customer.addSpending(100000.0);
    CHECK(customer.isVip());

    Product widget("SKU", "Widget", 100.0);
    OrderItem item(widget, 10);
    CHECK_NEAR(item.subtotal(), 1000.0);
    CHECK_THROWS(OrderItem(widget, 0), InvalidDataException);
    Warehouse finished("Finished", 2, 100);
    CHECK(!item.canBeReleased(finished));
    finished.store("SKU", 10);
    CHECK(item.canBeReleased(finished));
    item.release(finished);
    CHECK(finished.stockOf("SKU") == 0);

    finished.store("SKU", 20);
    SalesOrder order(customer);
    order.addItem(OrderItem(widget, 10));
    order.addItem(OrderItem(widget, 10));
    CHECK_NEAR(order.total(), 1900.0);
    Invoice invoice = order.makeInvoice(0.2);
    CHECK_NEAR(invoice.totalWithVat(), 2280.0);
    CHECK_THROWS(order.fulfil(finished, invoice), InvalidOrderStateException);
    CHECK(finished.stockOf("SKU") == 20);
    invoice.settle(customerAccount, factoryAccount);
    CHECK(invoice.isPaid());
    CHECK_NEAR(customerAccount.balance(), 2720.0);
    CHECK_NEAR(factoryAccount.balance(), 2280.0);
    order.fulfil(finished, invoice);
    CHECK(finished.stockOf("SKU") == 0);
    CHECK(customer.completedOrders() == 6);
    CHECK_THROWS(order.fulfil(finished, invoice), InvalidOrderStateException);

    SalesOrder emptyOrder(customer);
    CHECK_NEAR(emptyOrder.total(), 0.0);
    CHECK_THROWS(emptyOrder.makeInvoice(0.2), InvalidOrderStateException);

    BankAccount secondAccount("SECOND", 5000.0);
    BankAccount secondFactory("SECOND_FACTORY", 0.0);
    Customer secondCustomer("Alice", secondAccount);
    Warehouse small("Small", 1, 5);
    small.store("SKU", 5);
    SalesOrder largeOrder(secondCustomer);
    largeOrder.addItem(OrderItem(widget, 10));
    Invoice largeInvoice = largeOrder.makeInvoice(0.2);
    largeInvoice.settle(secondAccount, secondFactory);
    CHECK_THROWS(largeOrder.fulfil(small, largeInvoice), InsufficientStockException);
    CHECK(small.stockOf("SKU") == 5);
    CHECK(secondCustomer.completedOrders() == 0);
}

TEST_CASE(truckAndDelivery) {
    Material steel("M1", "Steel", 100.0, 2.5);
    Truck truck("TRK-1", 10.0);
    CHECK_NEAR(truck.freeCapacity(), 10.0);
    truck.loadCargo(steel, 4);
    CHECK_NEAR(truck.freeCapacity(), 0.0);
    CHECK_THROWS(truck.loadCargo(steel, 1), StorageOverflowException);
    CHECK_NEAR(truck.freeCapacity(), 0.0);
    truck.unload();
    CHECK_NEAR(truck.freeCapacity(), 10.0);
    truck.loadCargo(steel, 2);
    CHECK_NEAR(truck.freeCapacity(), 5.0);
    CHECK(!truck.completeTrip());
    CHECK_NEAR(truck.freeCapacity(), 10.0);
    for (int i = 2; i < 50; ++i) CHECK(!truck.completeTrip());
    CHECK(truck.completeTrip());
    CHECK_NEAR(truck.freeCapacity(), 10.0);

    Delivery delivery(truck, 120.0);
    CHECK_NEAR(delivery.cost(2.5), 300.0);
    CHECK_THROWS(delivery.arrive(), InvalidOrderStateException);
    delivery.route("City A");
    delivery.depart();
    CHECK_THROWS(delivery.depart(), InvalidOrderStateException);
    CHECK_THROWS(delivery.route("City B"), InvalidOrderStateException);
    delivery.arrive();
    CHECK_THROWS(delivery.arrive(), InvalidOrderStateException);
    delivery.route("City B");
    delivery.depart();
    delivery.arrive();
    CHECK_NEAR(truck.freeCapacity(), 10.0);
}

TEST_CASE(budget) {
    Budget budget;
    CHECK_THROWS(budget.remaining("IT"), ItemNotFoundException);
    budget.allocate("IT", 1000.0);
    CHECK_NEAR(budget.remaining("IT"), 1000.0);
    budget.spend("IT", 400.0);
    CHECK_NEAR(budget.remaining("IT"), 600.0);
    CHECK_THROWS(budget.spend("IT", 700.0), InsufficientFundsException);
    CHECK_NEAR(budget.remaining("IT"), 600.0);
    budget.allocate("IT", 200.0);
    CHECK_NEAR(budget.remaining("IT"), 800.0);
    budget.allocate("HR", 500.0);
    budget.reallocate("IT", "HR", 300.0);
    CHECK_NEAR(budget.remaining("IT"), 500.0);
    CHECK_NEAR(budget.remaining("HR"), 800.0);
    CHECK_THROWS(budget.reallocate("IT", "HR", 600.0), InsufficientFundsException);
    CHECK_NEAR(budget.remaining("IT"), 500.0);
    CHECK_NEAR(budget.remaining("HR"), 800.0);
    budget.close();
    CHECK_THROWS(budget.reallocate("IT", "HR", 1.0), InvalidOrderStateException);
    CHECK_THROWS(budget.remaining("Unknown"), ItemNotFoundException);
}

TEST_CASE(costCalculatorAndEnergyMeter) {
    Material steel("M1", "Steel", 100.0, 2.0);
    Product widget("SKU", "Widget", 500.0);
    BillOfMaterials bom(widget);
    bom.addLine(BomLine(steel, 2));
    CHECK_NEAR(bom.unitCost(), 200.0);

    CostCalculator calculator(0.25);
    CHECK_NEAR(calculator.fullCost(bom, 10), 2500.0);
    BankAccount account("CUSTOMER", 0.0);
    Customer customer("Bob", account);
    SalesOrder order(customer);
    order.addItem(OrderItem(widget, 10));
    CHECK_NEAR(order.total(), 5000.0);
    CHECK_NEAR(calculator.profit(order, bom, 10), 2500.0);

    EnergyMeter meter(5.0);
    CHECK_NEAR(meter.bill(), 0.0);
    meter.consume(10.0);
    CHECK_NEAR(meter.bill(), 50.0);
    meter.consume(0.0);
    CHECK_NEAR(meter.bill(), 50.0);
    CHECK_THROWS(meter.consume(-1.0), InvalidDataException);
    CHECK(meter.registerPeak(5.0));
    CHECK_NEAR(meter.bill(), 75.0);
    CHECK(!meter.registerPeak(4.0));
    CHECK_NEAR(meter.bill(), 95.0);
    CHECK(!meter.registerPeak(5.0));
    CHECK_NEAR(meter.bill(), 120.0);
    CHECK(meter.registerPeak(6.0));
    CHECK_NEAR(meter.bill(), 150.0);
    meter.resetPeriod();
    CHECK_NEAR(meter.bill(), 0.0);
    meter.consume(2.0);
    CHECK_NEAR(meter.bill(), 10.0);
}

TEST_CASE(safetyAndNotifications) {
    Employee ivan("Ivan", 1, 1000.0);
    Employee petr("Petr", 2, 1000.0);
    ProtectiveGear gear("helmet", 2);
    CHECK(gear.kind() == "helmet");
    CHECK(gear.wearLeft() == 2);
    gear.use();
    CHECK(gear.wearLeft() == 1);
    gear.use();
    CHECK(gear.wearLeft() == 0);
    CHECK_THROWS(gear.use(), SafetyViolationException);
    gear.replace(3);
    CHECK(gear.wearLeft() == 3);

    SafetyBriefing briefing("fire safety");
    CHECK_THROWS(briefing.admit(ivan, gear), SafetyViolationException);
    briefing.sign(ivan);
    briefing.admit(ivan, gear);
    CHECK(gear.wearLeft() == 2);
    CHECK_THROWS(briefing.admit(petr, gear), SafetyViolationException);
    CHECK(gear.wearLeft() == 2);

    Machine machine("M-1", "cnc", 100);
    ProductionLine line("Line");
    line.install(machine);
    line.start();
    Workshop workshop("Shop");
    Workshop other("Other");
    workshop.addLine(line);
    Incident minor(workshop, 2);
    CHECK(!minor.requiresEvacuation());
    CHECK(minor.happenedIn(workshop));
    CHECK(!minor.happenedIn(other));
    Incident major(workshop, 4);
    CHECK(major.requiresEvacuation());
    SafetyService service;
    service.handle(minor, workshop);
    CHECK(service.incidentsIn(workshop) == 1);
    CHECK(line.isRunning());
    service.handle(Incident(other, 5), workshop);
    CHECK(service.incidentsIn(workshop) == 1);
    CHECK(line.isRunning());
    service.handle(major, workshop);
    CHECK(service.incidentsIn(workshop) == 2);
    CHECK(!line.isRunning());

    Notification notification("Maintenance due");
    CHECK(notification.isUnread());
    notification.raisePriority();
    CHECK(notification.open() == "[уведомление] Maintenance due");
    CHECK(!notification.isUnread());
    CHECK(notification.open() == "[уведомление] Maintenance due");

    NotificationCenter center;
    center.publish("First");
    center.publish("Second");
    std::vector<std::string> messages = center.readAll();
    CHECK(messages.size() == 2);
    CHECK(messages[0] == "[уведомление] First");
    CHECK(messages[1] == "[уведомление] Second");
    CHECK(center.readAll().empty());

    Material steel("M1", "Steel", 100.0, 1.0);
    Warehouse warehouse("Main", 1, 100);
    warehouse.store("M1", 5);
    ReorderRule rule(steel, 10, 50);
    center.checkStock(rule, warehouse);
    std::vector<std::string> lowStock = center.readAll();
    CHECK(lowStock.size() == 1);
    CHECK(lowStock[0].find("Steel") != std::string::npos);
    warehouse.store("M1", 5);
    center.checkStock(rule, warehouse);
    CHECK(center.readAll().empty());
}

}  // namespace

int main() {
    int failedTests = 0;
    for (const TestCase& test : registry()) {
        const int before = g_failures;
        try {
            test.run();
        } catch (const std::exception& e) {
            fail(__FILE__, __LINE__, std::string("unexpected exception in ") + test.name + ": " + e.what());
        } catch (...) {
            fail(__FILE__, __LINE__, std::string("unexpected unknown exception in ") + test.name);
        }
        if (g_failures != before) {
            ++failedTests;
            std::cerr << "[FAILED] " << test.name << '\n';
        } else {
            std::cout << "[ OK ] " << test.name << '\n';
        }
    }
    std::cout << (static_cast<int>(registry().size()) - failedTests) << "/" << registry().size()
              << " tests passed\n";
    return failedTests == 0 ? 0 : 1;
}
