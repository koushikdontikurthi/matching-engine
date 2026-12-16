#include <cstdint>
#include <string>
#include <vector>
#include <iostream>
#include <cassert>

enum class Exchange : uint8_t { NYSE, NASDAQ };

struct Trade {
    std::uint64_t timestamp;
    std::string symbol;
    std::int64_t price;
    std::uint64_t quantity;
    Exchange exchange;
};

std::vector<Trade> mergeFeeds(const std::vector<Trade>& a,
                              const std::vector<Trade>& b) {
    std::vector<Trade> out;
    out.reserve(a.size() + b.size());
    size_t i = 0, j = 0;

    while (i < a.size() && j < b.size()) {
        if (a[i].timestamp < b[j].timestamp) {
            out.push_back(a[i]);
            i++;
        } else if (a[i].timestamp > b[j].timestamp) {
            out.push_back(b[j]);
            j++;
        } else {
            out.push_back(a[i]);
            out.push_back(b[j]);
            i++;
            j++;
        }
    }
    while (i < a.size()) {
        out.push_back(a[i]);
        i++;
    }
    while (j < b.size()) {
        out.push_back(b[j]);
        j++;
    }
    return out;
}

const char* toString(Exchange e) {
    switch (e) {
        case Exchange::NYSE:   return "NYSE";
        case Exchange::NASDAQ: return "NASDAQ";
    }
    return "UNKNOWN";
}

// returns true if timestamps never go down
bool isSorted(const std::vector<Trade>& v) {
    for (size_t k = 1; k < v.size(); k++) {
        if (v[k].timestamp < v[k - 1].timestamp) return false;
    }
    return true;
}

void runTests() {
    // Test 1: one feed empty
    {
        std::vector<Trade> a = {{1, "AAPL", 100, 10, Exchange::NYSE},
                                {2, "AAPL", 101, 10, Exchange::NYSE}};
        std::vector<Trade> b = {};
        auto out = mergeFeeds(a, b);
        assert(out.size() == 2);
        assert(isSorted(out));
    }
    // Test 2: both feeds empty
    {
        std::vector<Trade> a = {};
        std::vector<Trade> b = {};
        auto out = mergeFeeds(a, b);
        assert(out.size() == 0);
        assert(isSorted(out));
    }
    // Test 3: every timestamp is a tie
    {
        std::vector<Trade> a = {{1, "AAPL", 100, 10, Exchange::NYSE},
                                {1, "AAPL", 101, 10, Exchange::NYSE},
                                {1, "AAPL", 102, 10, Exchange::NYSE}};
        std::vector<Trade> b = {{1, "AAPL", 200, 20, Exchange::NASDAQ},
                                {1, "AAPL", 201, 20, Exchange::NASDAQ},
                                {1, "AAPL", 202, 20, Exchange::NASDAQ}};
        auto out = mergeFeeds(a, b);
        assert(out.size() == 6);
        assert(isSorted(out));
    }
    // Test 4: all of a comes before all of b
    {
        std::vector<Trade> a = {{1, "AAPL", 100, 10, Exchange::NYSE},
                                {2, "AAPL", 101, 10, Exchange::NYSE}};
        std::vector<Trade> b = {{8, "AAPL", 200, 20, Exchange::NASDAQ},
                                {9, "AAPL", 201, 20, Exchange::NASDAQ}};
        auto out = mergeFeeds(a, b);
        assert(out.size() == 4);
        assert(isSorted(out));
    }
    std::cout << "All tests passed ✅\n";
}

int main() {
    runTests();

    std::vector<Trade> nyse = {
        {1, "AAPL", 19010, 100, Exchange::NYSE},
        {4, "AAPL", 19012, 200, Exchange::NYSE},
        {5, "AAPL", 19013, 150, Exchange::NYSE},
        {9, "AAPL", 19015,  80, Exchange::NYSE},
    };
    std::vector<Trade> nasdaq = {
        {2, "AAPL", 19011,  50, Exchange::NASDAQ},
        {3, "AAPL", 19011,  75, Exchange::NASDAQ},
        {5, "AAPL", 19014,  60, Exchange::NASDAQ},
    };

    std::vector<Trade> merged = mergeFeeds(nyse, nasdaq);
    for (const Trade& t : merged) {
        std::cout << t.timestamp << "  "
                  << t.symbol << "  "
                  << t.price << "  "
                  << t.quantity << "  "
                  << toString(t.exchange) << "\n";
    }
    return 0;
}