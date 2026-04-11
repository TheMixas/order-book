#include "OrderBook.h"

#include <cassert>

#include "Messages.h"
#include "utils.h"

void OrderBook::add_order(const AddOrder *msg) {
    Order order;
    order.order_ref_num = read_be64((const uint8_t *) &msg->order_ref_num);
    order.price = read_be32((const uint8_t *) &msg->price);
    order.shares = read_be32((const uint8_t *) &msg->shares);
    order.stock_locate = read_be16((const uint8_t *) &msg->stock_locate);
    order.side = msg->side;

    orders[order.order_ref_num] = order;
    if (order.side == 'B') {
        bids[order.price] += order.shares;
    } else {
        asks[order.price] += order.shares;
    }
}

void OrderBook::delete_order(const OrderDelete *msg) {
    uint64_t ref = read_be64((const uint8_t *) &msg->order_ref_num);
    auto it = orders.find(ref);
    if (it == orders.end()) return;

    Order &order = it->second;

    if (order.side == 'B') {
        assert(bids[order.price] >= order.shares);
        bids[order.price] -= order.shares;
        if (bids[order.price] == 0) bids.erase(order.price);
    } else {
        assert(asks[order.price] >= order.shares);
        asks[order.price] -= order.shares;
        if (asks[order.price] == 0) asks.erase(order.price);
    }

    orders.erase(it);
}

void OrderBook::cancel_order(const OrderCancel *msg) {
    uint64_t ref = read_be64((const uint8_t *) &msg->order_ref_num);
    uint32_t cancelled_shares = read_be32((const uint8_t *) &msg->cancelled_shares);
    auto it = orders.find(ref);
    if (it == orders.end()) return;
    Order &order = it->second;

    if (order.side == 'B') {
        assert(bids[order.price] >= cancelled_shares);
        bids[order.price] -= cancelled_shares;
        if (bids[order.price] == 0) bids.erase(order.price);
    } else {
        assert(asks[order.price] >= cancelled_shares);
        asks[order.price] -= cancelled_shares;
        if (asks[order.price] == 0) asks.erase(order.price);
    }
    assert(order.shares >= cancelled_shares);
    order.shares -= cancelled_shares;
}

void OrderBook::execute_order(const OrderExecuted *msg) {
    uint64_t ref = read_be64((const uint8_t *) &msg->order_ref_num);
    uint32_t executed_shares = read_be32((const uint8_t *) &msg->executed_shares);
    auto it = orders.find(ref);
    if (it == orders.end()) return;
    Order &order = it->second;

    if (order.side == 'B') {
        assert(bids[order.price] >= executed_shares);
        bids[order.price] -= executed_shares;
        if (bids[order.price] == 0) bids.erase(order.price);
    } else {
        assert(asks[order.price] >= executed_shares);
        asks[order.price] -= executed_shares;
        if (asks[order.price] == 0) asks.erase(order.price);
    }

    assert(order.shares >= executed_shares);
    order.shares -= executed_shares;
    if (order.shares == 0) orders.erase(it);
}

void OrderBook::replace_order(const OrderReplace *msg) {
    uint64_t ref = read_be64((const uint8_t *) &msg->order_ref_num);
    uint64_t new_ref = read_be64((const uint8_t *)&msg->new_order_ref_num);
    uint32_t new_shares = read_be32((const uint8_t *)&msg->shares);
    uint32_t new_price = read_be32((const uint8_t *)&msg->price);
    auto it = orders.find(ref);
    if (it == orders.end()) return;
    Order &order = it->second;
    char old_side = order.side;
    uint32_t old_shares = order.shares;
    uint32_t old_price = order.price;
    uint16_t old_stock_locate = order.stock_locate;

    if (old_side == 'B') {
        assert(bids[order.price] >= order.shares);
        bids[order.price] -= order.shares;
        if (bids[order.price] == 0) bids.erase(order.price);
    }else {
        assert(asks[order.price] >= order.shares);
        asks[order.price] -= order.shares;
        if (asks[order.price] == 0) asks.erase(order.price);
    }

    orders.erase(it);
    Order new_order{};
    new_order.order_ref_num = new_ref;
    new_order.price = new_price;
    new_order.shares = new_shares;
    new_order.side = old_side;
    new_order.stock_locate = old_stock_locate;
    orders[new_order.order_ref_num] = new_order;
    if (old_side == 'B') {
        bids[new_price] += new_shares;
    } else {
        asks[new_price] += new_shares;
    }
}
