#include "matching_engine.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <random>
#include <vector>

using namespace matching;
using Clock = std::chrono::steady_clock;

namespace {

double percentile(std::vector<double>& sorted_ns, double pct) {
    if (sorted_ns.empty()) return 0.0;
    std::size_t idx = static_cast<std::size_t>(pct * (sorted_ns.size() - 1));
    return sorted_ns[idx];
}

void report(const std::string& label, std::vector<double>& samples_ns) {
    std::sort(samples_ns.begin(), samples_ns.end());
    double p50 = percentile(samples_ns, 0.50);
    double p99 = percentile(samples_ns, 0.99);
    double p999 = percentile(samples_ns, 0.999);
    double sum = 0;
    for (double v : samples_ns) sum += v;
    double mean = samples_ns.empty() ? 0.0 : sum / samples_ns.size();

    std::cout << std::fixed << std::setprecision(1);
    std::cout << label << "  (n=" << samples_ns.size() << ")\n"
              << "  mean:  " << mean << " ns\n"
              << "  p50:   " << p50 << " ns\n"
              << "  p99:   " << p99 << " ns\n"
              << "  p99.9: " << p999 << " ns\n\n";
}

} // namespace

int main(int argc, char** argv) {
    std::size_t num_orders = 1'000'000;
    if (argc > 1) num_orders = std::stoul(argv[1]);

    std::mt19937_64 rng(42);
    std::uniform_int_distribution<Price> price_dist(9'900, 10'100); // ticks around 100.00
    std::uniform_int_distribution<Quantity> qty_dist(1, 100);
    std::bernoulli_distribution side_dist(0.5);

    MatchingEngine engine;

    std::vector<double> insert_latencies_ns;
    std::vector<double> match_latencies_ns;
    insert_latencies_ns.reserve(num_orders);

    OrderId id = 1;
    std::size_t total_trades = 0;

    for (std::size_t i = 0; i < num_orders; ++i) {
        Side side = side_dist(rng) ? Side::Buy : Side::Sell;
        Price price = price_dist(rng);
        Quantity qty = qty_dist(rng);
        Order order(id++, side, OrderType::Limit, price, qty);

        auto start = Clock::now();
        auto trades = engine.submit(order);
        auto end = Clock::now();

        double elapsed_ns = std::chrono::duration<double, std::nano>(end - start).count();
        insert_latencies_ns.push_back(elapsed_ns);
        if (!trades.empty()) {
            match_latencies_ns.push_back(elapsed_ns);
            total_trades += trades.size();
        }
    }

    std::cout << "Order Matching Engine Benchmark\n"
              << "================================\n"
              << "Orders submitted: " << num_orders << "\n"
              << "Trades generated: " << total_trades << "\n"
              << "Resting orders remaining: " << engine.book().order_count() << "\n\n";

    report("submit() - all orders (insert or match)", insert_latencies_ns);
    if (!match_latencies_ns.empty()) {
        report("submit() - orders that produced a trade", match_latencies_ns);
    }

    return 0;
}
