#include <cstdint>
#include <map>
#include <unordered_map>

#include "Messages.h"
#pragma once
struct Order {
	std::uint64_t order_ref_num;  // 8 bytes
    uint32_t price;          // 4 bytes
    uint32_t shares;         // 4 bytes
    uint16_t stock_locate;   // 2 bytes
    char     side;           // 1 byte
                             // 1 byte padding to align to 8
};

class OrderBook{
	public:
		void add_order(const AddOrder* msg);
		void delete_order(const OrderDelete* msg);
		void cancel_order(const OrderCancel* msg);
		void execute_order(const OrderExecuted* msg);
		void replace_order(const OrderReplace* msg);
		std::map<uint32_t, uint64_t, std::greater<uint32_t>> get_bids() const{
			return bids;
		}
		std::map<uint32_t, uint64_t> get_asks() const{
			return asks;
		}

	private:
		std::unordered_map<uint64_t, Order> orders;
		std::map<uint32_t, uint64_t, std::greater<uint32_t>> bids;  // highest first
		std::map<uint32_t, uint64_t>                          asks;  // lowest first
};

