#include "../include/Order.h"
#include <cstring>

Order::Order()
    : orderId(0), sourceHub(-1), destHub(-1), status(STATUS_PENDING) {
    customer[0] = '\0';
}

Order::Order(int id, const char* name, int src, int dst)
    : orderId(id), sourceHub(src), destHub(dst), status(STATUS_PENDING) {
    strncpy(customer, name, 49);
    customer[49] = '\0';
}

const char* statusName(int status) {
    switch (status) {
        case STATUS_PENDING:    return "Pending";
        case STATUS_IN_TRANSIT: return "In transit";
        case STATUS_DELIVERED:  return "Delivered";
        default:                return "Unknown";
    }
}
