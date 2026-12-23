#pragma once
#include <string>
#include <vector>
#include "booking.hpp"

// Налоговое правило
class TaxRule {
    std::string name_;
    int ratePercent_;
public:
    TaxRule(const std::string& name, int ratePercent) : name_(name), ratePercent_(ratePercent) {
        if (name_.empty()) throw InvalidDataException("пустое название налога");
        if (ratePercent_ < 0 || ratePercent_ > 100) throw InvalidDataException("ставка налога вне диапазона 0..100");
    }
    const std::string& name() const { return name_; }
    int ratePercent() const { return ratePercent_; }
    Money taxFor(const Money& base) const { return base.percentOf(ratePercent_); }
    Money withTax(const Money& base) const { return base.add(taxFor(base)); }
};

// Строка счёта
class InvoiceItem {
    std::string description_;
    Money unitPrice_;
    int quantity_;
public:
    InvoiceItem(const std::string& description, const Money& unitPrice, int quantity)
        : description_(description), unitPrice_(unitPrice), quantity_(quantity) {
        if (description_.empty()) throw InvalidDataException("пустое описание позиции счёта");
        if (quantity_ <= 0) throw InvalidDataException("количество должно быть положительным");
    }
    const std::string& description() const { return description_; }
    int quantity() const { return quantity_; }
    Money total() const { return unitPrice_.multiply(quantity_); }
    void increaseQuantity(int extra) {
        if (extra <= 0) throw InvalidDataException("добавка должна быть положительной");
        quantity_ += extra;
    }
};

// Способ оплаты
enum class PaymentMethod { Cash, Card, Transfer };

// Платёж по счёту
class Payment {
    int paymentId_;
    Money amount_;
    PaymentMethod method_;
    bool paid_ = false;
public:
    Payment(int paymentId, const Money& amount, PaymentMethod method)
        : paymentId_(paymentId), amount_(amount), method_(method) {
        if (paymentId_ <= 0) throw InvalidPaymentException("неверный номер платежа");
        if (amount_.isZero()) throw InvalidPaymentException("нулевая сумма платежа");
    }
    int paymentId() const { return paymentId_; }
    Money amount() const { return amount_; }
    bool isPaid() const { return paid_; }
    void process() {
        if (paid_) throw InvalidPaymentException("платёж уже проведён");
        paid_ = true;
    }
    std::string methodName() const {
        if (method_ == PaymentMethod::Card) return "карта";
        if (method_ == PaymentMethod::Transfer) return "перевод";
        return "наличные";
    }
};

// Счёт гостю
class Invoice {
    int invoiceId_;
    Guest* guest_;
    std::vector<InvoiceItem> items_;
    std::vector<Payment> payments_;
    TaxRule taxRule_;
public:
    Invoice(int invoiceId, Guest& guest, const TaxRule& taxRule)
        : invoiceId_(invoiceId), guest_(&guest), taxRule_(taxRule) {
        if (invoiceId <= 0) throw InvalidDataException("неверный номер счёта");
    }
    int invoiceId() const { return invoiceId_; }
    const Guest& guest() const { return *guest_; }
    const std::vector<Payment>& payments() const { return payments_; }
    void addItem(const InvoiceItem& item) { items_.push_back(item); }
    Money subtotal() const {
        Money sum;
        for (const InvoiceItem& item : items_) sum = sum.add(item.total());
        return sum;
    }
    Money taxAmount() const { return taxRule_.taxFor(subtotal()); }
    Money total() const { return taxRule_.withTax(subtotal()); }
    void addPayment(Payment payment) {
        if (payment.amount().cents() > balanceDue().cents())
            throw InvalidPaymentException("переплата по счёту");
        payment.process();
        payments_.push_back(payment);
    }
    Money paidAmount() const {
        Money sum;
        for (const Payment& payment : payments_) sum = sum.add(payment.amount());
        return sum;
    }
    Money balanceDue() const { return total().subtract(paidAmount()); }
    bool isSettled() const { return balanceDue().isZero(); }
};

// Депозит по брони
class Deposit {
    Reservation* reservation_;
    Money amount_;
    bool held_ = true;
public:
    Deposit(Reservation& reservation, const Money& amount) : reservation_(&reservation), amount_(amount) {}
    Money amount() const { return amount_; }
    bool isHeld() const { return held_; }
    void applyToInvoice(Invoice& invoice, int paymentId) {
        if (!held_) throw InvalidPaymentException("депозит не удерживается");
        invoice.addPayment(Payment(paymentId, amount_, PaymentMethod::Card));
        held_ = false;
    }
    Money release() {
        if (!held_) throw InvalidPaymentException("депозит уже возвращён");
        held_ = false;
        return amount_;
    }
};

// Возврат платежа
class Refund {
    const Payment* payment_;
    Money amount_;
    std::string reason_;
public:
    Refund(const Payment& payment, const Money& amount, const std::string& reason)
        : payment_(&payment), amount_(amount), reason_(reason) {
        if (!payment_->isPaid()) throw InvalidPaymentException("возврат по неоплаченному платежу");
        if (amount_.cents() > payment_->amount().cents()) throw InvalidPaymentException("возврат больше платежа");
        if (reason_.empty()) throw InvalidDataException("не указана причина возврата");
    }
    Money amount() const { return amount_; }
    bool isFull() const { return amount_.cents() == payment_->amount().cents(); }
    Money remainder() const { return payment_->amount().subtract(amount_); }
};
