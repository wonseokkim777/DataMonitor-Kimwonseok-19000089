#pragma once
#include <algorithm>
#include <chrono>
#include <ctime>
#include <random>
#include <string>
#include <vector>

enum class OrderStatus  { PENDING, PROCESSING, COMPLETED, CANCELLED };
enum class SampleStatus { NORMAL, LOW, CRITICAL, OUT_OF_STOCK };

struct Order {
    int         id;
    std::string product;
    int         quantity;
    OrderStatus status;
    std::string timestamp;
};

struct SampleItem {
    int          id;
    std::string  name;
    int          stock;
    int          minStock;
    std::string  location;
    SampleStatus status;
};

inline std::string nowStr() {
    auto t = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    char buf[20];
    tm local{};
    localtime_s(&local, &t);
    strftime(buf, sizeof(buf), "%H:%M:%S", &local);
    return buf;
}

class DataStore {
public:
    DataStore() : rng_(std::random_device{}()) { init(); }

    void tick() {
        for (auto& o : orders_) {
            if (o.status == OrderStatus::PENDING && chance(30))
                o.status = OrderStatus::PROCESSING;
            else if (o.status == OrderStatus::PROCESSING && chance(20))
                o.status = OrderStatus::COMPLETED;
        }

        auto isCompleted = [](const Order& o) { return o.status == OrderStatus::COMPLETED; };
        if (orders_.size() > 10)
            orders_.erase(std::remove_if(orders_.begin(), orders_.end(), isCompleted), orders_.end());

        if (chance(40) && orders_.size() < 12)
            addOrder();

        for (auto& s : samples_) {
            if (chance(25)) {
                int delta = std::uniform_int_distribution<>(-5, 2)(rng_);
                s.stock = std::max(0, s.stock + delta);
            }
            if (s.stock == 0 && chance(15))
                s.stock = std::uniform_int_distribution<>(10, 30)(rng_);
            s.status = calcStatus(s);
        }

        lastUpdate_ = nowStr();
    }

    const std::vector<Order>&      orders()     const { return orders_; }
    const std::vector<SampleItem>& samples()    const { return samples_; }
    const std::string&             lastUpdate() const { return lastUpdate_; }

private:
    std::mt19937            rng_;
    std::vector<Order>      orders_;
    std::vector<SampleItem> samples_;
    std::string             lastUpdate_;
    int                     nextOrderId_ = 1000;

    bool chance(int pct) {
        return std::uniform_int_distribution<>(0, 99)(rng_) < pct;
    }

    static SampleStatus calcStatus(const SampleItem& s) {
        if (s.stock == 0)             return SampleStatus::OUT_OF_STOCK;
        if (s.stock < s.minStock / 2) return SampleStatus::CRITICAL;
        if (s.stock < s.minStock)     return SampleStatus::LOW;
        return SampleStatus::NORMAL;
    }

    void addOrder() {
        static const char* products[] = {
            "A1-\xEC\x8B\x9C\xEC\x95\xBD",
            "B2-\xEB\xB2\x84\xED\x8D\xBC",
            "C3-\xED\x91\x9C\xEC\xA4\x80\xED\x92\x88",
            "D4-\xEC\x9A\xA9\xEB\xA7\xA4",
            "E5-\xED\x82\xA4\xED\x8A\xB8",
            "F6-\xED\x95\x84\xED\x84\xB0",
            "G7-\xEC\xB9\xBC\xEB\x9F\xBC",
            "H8-\xEC\x84\xB8\xED\x8F\xAC\xEC\xA3\xBC",
        };
        int idx = std::uniform_int_distribution<>(0, 7)(rng_);
        orders_.push_back({
            nextOrderId_++,
            products[idx],
            std::uniform_int_distribution<>(1, 50)(rng_),
            OrderStatus::PENDING,
            nowStr()
        });
    }

    void init() {
        for (int i = 0; i < 8; ++i) addOrder();
        orders_[0].status = OrderStatus::PROCESSING;
        orders_[1].status = OrderStatus::PROCESSING;
        orders_[2].status = OrderStatus::COMPLETED;

        struct Init { const char* name; int stock; int minStock; const char* loc; };
        static const Init inits[] = {
            {"PBS \xEB\xB2\x84\xED\x8D\xBC",                                           45, 20, "\xEB\x83\x89\xEC\x9E\xA5 A-1"},
            {"\xEC\x97\x90\xED\x83\x84\xEC\x98\xB4 96%",                               8,  15, "\xEC\x8B\x9C\xEC\x95\xBD\xEC\x9E\xA5 B-2"},
            {"\xED\x91\x9C\xEC\xA4\x80\xEB\x8B\xA8\xEB\xB0\xB1\xEC\xA7\x88",         22, 10, "\xEB\x83\x89\xEB\x8F\x99 C-3"},
            {"DMSO",                                                                     0,  5,  "\xEC\x8B\x9C\xEC\x95\xBD\xEC\x9E\xA5 D-1"},
            {"\xEC\x84\xB8\xED\x8F\xAC\xEB\xB0\xB0\xEC\x96\x91\xEB\xB0\xB0\xEC\xA7\x80", 31, 25, "\xEB\x83\x89\xEC\x9E\xA5 A-2"},
            {"HCl 1M",                                                                  12, 10, "\xEC\x82\xB0\xEC\x84\xB1 Cab."},
            {"NaOH 1M",                                                                 3,  10, "\xEC\x97\xBC\xEA\xB8\xB0 Cab."},
            {"\xEC\x95\x84\xEC\x84\xB8\xED\x86\xA0\xEB\x8B\x88\xED\x8A\xB8\xEB\xA6\xB4", 18, 12, "HPLC E-1"},
            {"\xEB\xA9\x94\xED\x83\x84\xEC\x98\xB4",                                  7,  15, "HPLC E-2"},
            {"\xEC\xA6\x9D\xEB\xA5\x98\xEC\x88\x98",                                  60, 30, "\xEC\xA0\x95\xEC\xA0\x9C\xEC\x88\x98 \xED\x83\xB1\xED\x81\xAC"},
        };

        int id = 1;
        for (const auto& ini : inits) {
            SampleItem s;
            s.id       = id++;
            s.name     = ini.name;
            s.stock    = ini.stock;
            s.minStock = ini.minStock;
            s.location = ini.loc;
            s.status   = calcStatus(s);
            samples_.push_back(s);
        }
        lastUpdate_ = nowStr();
    }
};
