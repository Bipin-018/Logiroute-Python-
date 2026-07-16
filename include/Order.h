#ifndef ORDER_H
#define ORDER_H

// Order status, tracked in the BST after dispatch.
const int STATUS_PENDING    = 0;
const int STATUS_IN_TRANSIT = 1;
const int STATUS_DELIVERED  = 2;

// Plain data. Lives in the Circular Queue (pending) and the OrderTree (history).
struct Order {
    int  orderId;
    char customer[50];
    int  sourceHub;      // vertex index
    int  destHub;        // vertex index
    int  status;

    Order();
    Order(int id, const char* name, int src, int dst);
};

const char* statusName(int status);   // "Pending" / "In transit" / "Delivered"

#endif
