#pragma once
#include <algorithm>
#include <string>
#include <vector>
#include "equipment.hpp"
#include "warehouse.hpp"

// Строка спецификации изделия
class BomLine {
    const Material* material_;
    int perUnit_;
public:
    BomLine(const Material& m, int perUnit) : material_(&m), perUnit_(perUnit) {}
    void reserveFrom(Warehouse& w, int units) const { w.withdraw(material_->code(), perUnit_ * units); }
    bool isAvailable(const Warehouse& w, int units) const { return w.stockOf(material_->code()) >= perUnit_ * units; }
    double cost() const { return material_->costOf(perUnit_); }
};

// Спецификация (состав изделия)
class BillOfMaterials {
    const Product* product_;
    std::vector<BomLine> lines_;
public:
    explicit BillOfMaterials(const Product& p) : product_(&p) {}
    const Product& product() const { return *product_; }
    void addLine(const BomLine& line) { lines_.push_back(line); }
    double unitCost() const {
        double total = 0;
        for (const auto& l : lines_) total += l.cost();
        return total;
    }
    void consume(Warehouse& w, int units) const {
        for (const auto& l : lines_)
            if (!l.isAvailable(w, units)) throw InsufficientStockException("не хватает материалов на " + product_->title());
        for (const auto& l : lines_) l.reserveFrom(w, units);
    }
};

// Производственная линия
class ProductionLine {
    std::string name_;
    std::vector<Machine*> machines_;
    bool running_ = false;
    int stopCount_ = 0;
public:
    explicit ProductionLine(const std::string& name) : name_(name) {}
    const std::string& name() const { return name_; }
    void install(Machine& m) { machines_.push_back(&m); }
    void start() {
        if (machines_.empty()) throw MachineUnavailableException("на линии " + name_ + " нет станков");
        running_ = true;
    }
    void emergencyStop() { running_ = false; }
    bool isRunning() const { return running_; }
    int throughput() const {
        if (machines_.empty()) return 0;
        int slowest = machines_.front()->unitsPerHour();
        for (const Machine* m : machines_) slowest = std::min(slowest, m->unitsPerHour());
        return slowest;
    }
    void runFor(const Worker& w, int hours, int year) {
        if (!running_) throw MachineUnavailableException("линия " + name_ + " остановлена");
        for (Machine* m : machines_) m->operate(w, hours, year);
    }
    bool isUnstable() {
        if (!running_) ++stopCount_;
        return stopCount_ > 3;
    }
};

// Партия продукции
class ProductBatch {
    const Product* product_;
    int size_;
    int defects_ = 0;
    bool approved_ = false;
    int reworked_ = 0;
public:
    ProductBatch(const Product& p, int size) : product_(&p), size_(size) {}
    const Product& product() const { return *product_; }
    int size() const { return size_; }
    int defects() const { return defects_; }
    int goodUnits() const { return size_ - defects_; }
    void markDefects(int count) {
        if (count < 0 || count > goodUnits()) throw InvalidDataException("неверное число брака");
        defects_ += count;
    }
    double defectRate() const { return static_cast<double>(defects_) / size_; }
    void approve() { approved_ = true; }
    void ship(Warehouse& w) {
        if (!approved_) throw QualityCheckFailedException("партия не прошла контроль");
        w.store(product_->sku(), goodUnits());
        approved_ = false;
    }
    void rework(int count) {
        if (count <= 0 || count > defects_) throw InvalidDataException("неверное число доработок");
        defects_ -= count;
        reworked_ += count;
    }
};

// Производственный заказ
class ProductionOrder {
    const BillOfMaterials* bom_;
    int planned_;
    int produced_ = 0;
    bool started_ = false;
public:
    ProductionOrder(const BillOfMaterials& bom, int planned) : bom_(&bom), planned_(planned) {
        if (planned <= 0) throw InvalidDataException("неверный план выпуска");
    }
    void launch(Warehouse& materials) {
        if (started_) throw InvalidOrderStateException("заказ уже запущен");
        bom_->consume(materials, planned_);
        started_ = true;
    }
    ProductBatch produce(ProductionLine& line, Worker& w, int year) {
        if (!started_ || produced_ >= planned_) throw InvalidOrderStateException("нечего производить");
        int rate = line.throughput();
        if (rate == 0) throw MachineUnavailableException("линия без оборудования");
        int remaining = planned_ - produced_;
        line.runFor(w, (remaining + rate - 1) / rate, year);
        w.registerOutput(remaining);
        produced_ = planned_;
        return ProductBatch(bom_->product(), remaining);
    }
    int planned() const { return planned_; }
    int produced() const { return produced_; }
    double progress() const { return 100.0 * produced_ / planned_; }
};

// Производственный план
class ProductionPlan {
    std::vector<const ProductionOrder*> orders_;
    int month_;
public:
    explicit ProductionPlan(int month) : month_(month) {}
    void include(const ProductionOrder& o) { orders_.push_back(&o); }
    double completion() const {
        if (orders_.empty()) return 0;
        double sum = 0;
        for (const auto* o : orders_) sum += o->progress();
        return sum / orders_.size();
    }
    bool isFulfilled() const { return !orders_.empty() && completion() >= 100; }
};

// Цех
class Workshop {
    std::string title_;
    std::vector<ProductionLine*> lines_;
    std::vector<const Worker*> staff_;
    double areaM2_ = 1000;
public:
    explicit Workshop(const std::string& title) : title_(title) {}
    void addLine(ProductionLine& l) { lines_.push_back(&l); }
    void hire(const Worker& w) { staff_.push_back(&w); }
    int hourlyCapacity() const {
        int total = 0;
        for (const auto* l : lines_) total += l->throughput();
        return total;
    }
    void evacuate() {
        for (auto* l : lines_) l->emergencyStop();
    }
    int exhaustedCount() const {
        int n = 0;
        for (const auto* w : staff_) n += w->isExhausted();
        return n;
    }
    double capacityPerSquareMeter() const { return hourlyCapacity() / areaM2_; }
};
