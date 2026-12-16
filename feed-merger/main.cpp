#include <cstdint>
#include <string>
#include <vector>
#include <iostream>

enum class Exchange : uint8_t {NYSE, NASDAQ};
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
    size_t i = 0, j = 0;
    out.reserve(a.size() + b.size());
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

const char* toString(Exchange e) {                         // 1
    switch (e) {
        case Exchange::NYSE:   return "NYSE";
        case Exchange::NASDAQ: return "NASDAQ";
    }
    return "UNKNOWN";
}

int main() {
    std::vector<Trade> nyse = {                            // 2
        {1, "AAPL", 19010, 100, Exchange::NYSE},
        {4, "AAPL", 19012, 200, Exchange::NYSE},
        {5, "AAPL", 19013, 150, Exchange::NYSE},
        {9, "AAPL", 19015,  80, Exchange::NYSE},
    };

    std::vector<Trade> nasdaq = {
        {2, "AAPL", 19011,  50, Exchange::NASDAQ},
        {3, "AAPL", 19011,  75, Exchange::NASDAQ},
        {5, "AAPL", 19014,  60, Exchange::NASDAQ},         // 3
    };

    std::vector<Trade> merged = mergeFeeds(nyse, nasdaq);  // 4

    for (const Trade& t : merged) {                        // 5
        std::cout << t.timestamp << "  "
                  << t.symbol << "  "
                  << t.price << "  "
                  << t.quantity << "  "
                  << toString(t.exchange) << "\n";
    }
    return 0;
}

    
