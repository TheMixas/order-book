#include <chrono>
#include <iostream>
#include <string>

#include "MappedFile.h"
#include "OrderBook.h"
#include "utils.h"
std::array<OrderBook, 65536> books;
void parse_itch_file(const MappedFile& f) {
    uint64_t counts[256] = {};
    const uint8_t* ptr = f.data;
    const uint8_t* end = f.data + f.size;

    while (ptr + 2 <= end) {
        uint16_t msg_len = read_be16(ptr);
        ptr += 2;

        if (ptr + msg_len > end) break;

        char type = static_cast<char>(*ptr);

        switch (type) {
            case 'S': { reinterpret_cast<const Header*>(ptr);                    counts['S']++; break; }
            case 'R': {
                auto* msg = reinterpret_cast<const StockDirectory*>(ptr);
                // uint16_t locate = read_be16((const uint8_t*)&msg->stock_locate);
                // std::string symbol(msg->stock, 8);
                // std::cout << locate << " " << symbol << "\n";
                counts['R']++;
                break;
            }            case 'H': { reinterpret_cast<const StockTradingAction*>(ptr);        counts['H']++; break; }
            case 'Y': { reinterpret_cast<const RegSHORestriction*>(ptr);         counts['Y']++; break; }
            case 'L': { reinterpret_cast<const MarketParticipantPosition*>(ptr); counts['L']++; break; }
            case 'V': { reinterpret_cast<const MWCBDeclineLevel*>(ptr);          counts['V']++; break; }
            case 'W': { reinterpret_cast<const MWCBStatus*>(ptr);                counts['W']++; break; }
            case 'K': { reinterpret_cast<const QuotingPeriodUpdate*>(ptr);       counts['K']++; break; }
            case 'J': { reinterpret_cast<const LULDAuctionCollar*>(ptr);         counts['J']++; break; }
            case 'h': { reinterpret_cast<const OperationalHalt*>(ptr);           counts['h']++; break; }
            case 'A': {
                auto* msg = reinterpret_cast<const AddOrder*>(ptr);
                uint16_t locate = read_be16((const uint8_t *)&msg->stock_locate);
                books[locate].add_order(msg);
                counts['A']++;
                break;
            }
            case 'F': {
                auto* msg = reinterpret_cast<const AddOrderMPID*>(ptr);
                books[read_be16((const uint8_t*)&msg->stock_locate)].add_order(msg);
                counts['F']++;
                break;
            }
            case 'E': {
                auto* msg = reinterpret_cast<const OrderExecuted*>(ptr);
                books[read_be16((const uint8_t*)&msg->stock_locate)].execute_order(msg);
                counts['E']++;
                break;
            }
            case 'C': { reinterpret_cast<const OrderExecutedPrice*>(ptr);        counts['C']++; break; }
            case 'X': {
                auto* msg = reinterpret_cast<const OrderCancel*>(ptr);
                books[read_be16((const uint8_t*)&msg->stock_locate)].cancel_order(msg);
                counts['X']++;
                break;
            }
            case 'D': {
                auto* msg = reinterpret_cast<const OrderDelete*>(ptr);
                uint16_t locate = read_be16((const uint8_t *)&msg->stock_locate);
                books[locate].delete_order(msg);
                counts['D']++;
                break;
            }
            case 'U': {
                auto* msg = reinterpret_cast<const OrderReplace*>(ptr);
                books[read_be16((const uint8_t*)&msg->stock_locate)].replace_order(msg);
                counts['U']++;
                break;
            }
            case 'P': { reinterpret_cast<const Header*>(ptr);                    counts['P']++; break; }
            case 'Q': { reinterpret_cast<const Header*>(ptr);                    counts['Q']++; break; }
            case 'B': { reinterpret_cast<const Header*>(ptr);                    counts['B']++; break; }
            case 'I': { reinterpret_cast<const Header*>(ptr);                    counts['I']++; break; }
            case 'N': { reinterpret_cast<const Header*>(ptr);                    counts['N']++; break; }
            default:  {                                                                          break; }
        }

        ptr += msg_len;
    }

    std::cout << "SystemEvent:              " << counts['S'] << "\n";
    std::cout << "StockDirectory:           " << counts['R'] << "\n";
    std::cout << "StockTradingAction:       " << counts['H'] << "\n";
    std::cout << "RegSHORestriction:        " << counts['Y'] << "\n";
    std::cout << "MarketParticipantPos:     " << counts['L'] << "\n";
    std::cout << "MWCBDeclineLevel:         " << counts['V'] << "\n";
    std::cout << "MWCBStatus:               " << counts['W'] << "\n";
    std::cout << "QuotingPeriodUpdate:      " << counts['K'] << "\n";
    std::cout << "LULDAuctionCollar:        " << counts['J'] << "\n";
    std::cout << "OperationalHalt:          " << counts['h'] << "\n";
    std::cout << "AddOrder:                 " << counts['A'] << "\n";
    std::cout << "AddOrderMPID:             " << counts['F'] << "\n";
    std::cout << "OrderExecuted:            " << counts['E'] << "\n";
    std::cout << "OrderExecutedPrice:       " << counts['C'] << "\n";
    std::cout << "OrderCancel:              " << counts['X'] << "\n";
    std::cout << "OrderDelete:              " << counts['D'] << "\n";
    std::cout << "OrderReplace:             " << counts['U'] << "\n";
    std::cout << "TradeNonCross:            " << counts['P'] << "\n";
    std::cout << "CrossTrade:               " << counts['Q'] << "\n";
    std::cout << "BrokenTrade:              " << counts['B'] << "\n";
    std::cout << "NOII:                     " << counts['I'] << "\n";
    std::cout << "RPII:                     " << counts['N'] << "\n";

    uint64_t total = 0;
    for (auto c : counts) total += c;
    std::cout << "Total:                    " << total << "\n";
}
void print_top5(const OrderBook& book, const std::string& symbol) {
    std::cout << "\n=== " << symbol << " ===\n";
    std::cout << "ASKS (lowest first):\n";
    int i = 0;
    auto asks = book.get_asks();
    for (auto it = asks.begin(); it != asks.end() && i < 5; ++it, ++i) {
        std::cout << "  $" << it->first / 10000.0 << " -> " << it->second << " shares\n";
    }
    std::cout << "BIDS (highest first):\n";
    i = 0;
    auto bids = book.get_bids();
    for (auto it = bids.begin(); it != bids.end() && i < 5; ++it, ++i) {
        std::cout << "  $" << it->first / 10000.0 << " -> " << it->second << " shares\n";
    }
}

int AAPL_LOCATE = 8813; // random stock to test top 5 bids and asks

int main(){
    const std::string path = "data/12302019.NASDAQ_ITCH50";

    MappedFile file(path);

    std::cout << "Starting!"<< std::endl;

    auto start = std::chrono::high_resolution_clock::now();
    parse_itch_file(file);
    auto stop = std::chrono::high_resolution_clock::now();

    double seconds = std::chrono::duration<double>(stop - start).count();
    uint64_t total = 0;

    std::cout << "Elapsed:    " << seconds << "s\n";
    std::cout << "Throughput: " << (268744780.0 / seconds / 1e6) << "M msg/sec\n";
    print_top5(books[AAPL_LOCATE], "AAPL");
}
