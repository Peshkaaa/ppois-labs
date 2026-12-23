#pragma once
#include <algorithm>
#include <string>
#include <vector>
#include "production.hpp"

// Стандарт качества
class QualityStandard {
    std::string code_;
    double maxDefectRate_;
    int revision_ = 1;
public:
    QualityStandard(const std::string& code, double maxRate) : code_(code), maxDefectRate_(maxRate) {}
    const std::string& code() const { return code_; }
    bool isSatisfiedBy(const ProductBatch& b) const { return b.defectRate() <= maxDefectRate_; }
    void tighten(double factor) {
        if (factor <= 0 || factor >= 1) throw InvalidDataException("коэффициент от 0 до 1");
        maxDefectRate_ *= factor;
    }
    void publishRevision(double newRate) {
        if (newRate < 0 || newRate > 1) throw InvalidDataException("доля брака от 0 до 1");
        maxDefectRate_ = newRate;
        ++revision_;
    }
};

// Отчёт о дефекте
class DefectReport {
    std::string description_;
    int severity_;
    bool resolved_ = false;
    const Engineer* assignee_ = nullptr;
public:
    DefectReport(const std::string& d, int severity) : description_(d), severity_(severity) {}
    void resolve() { resolved_ = true; }
    bool blocksRelease() const { return !resolved_ && severity_ >= 3; }
    void escalate() { severity_ = std::min(5, severity_ + 1); }
    void assignTo(const Engineer& e) {
        if (resolved_) throw InvalidOrderStateException("дефект уже устранён");
        assignee_ = &e;
    }
};

// Контролёр качества
class QualityInspector {
    const Employee* person_;
    int inspections_ = 0;
public:
    explicit QualityInspector(const Employee& e) : person_(&e) {}
    void inspect(ProductBatch& b, const QualityStandard& s, int foundDefects) {
        b.markDefects(foundDefects);
        ++inspections_;
        if (!s.isSatisfiedBy(b))
            throw QualityCheckFailedException("брак выше нормы " + s.code() + ", проверил " + person_->name());
        b.approve();
    }
    int inspectionCount() const { return inspections_; }
};

// Лабораторное испытание образца
class LabTest {
    double minStrength_;
    std::vector<double> samples_;
    int rejected_ = 0;
public:
    explicit LabTest(double minStrength) : minStrength_(minStrength) {}
    void addSample(double value) { samples_.push_back(value); }
    double average() const {
        if (samples_.empty()) throw ItemNotFoundException("нет образцов");
        double sum = 0;
        for (double v : samples_) sum += v;
        return sum / samples_.size();
    }
    bool passed() const { return average() >= minStrength_; }
    bool rejectOutlier(double value) {
        bool bad = value <= 0;
        if (bad) ++rejected_; else addSample(value);
        return bad;
    }
};
