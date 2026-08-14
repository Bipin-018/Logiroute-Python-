# order.py — Port of Order.h / Order.cpp
# Plain data object. Lives in CircularQueue (pending) and OrderTree (history).

STATUS_PENDING = 0
STATUS_IN_TRANSIT = 1
STATUS_DELIVERED = 2


def status_name(status):
    """Map numeric status to display string."""
    if status == STATUS_PENDING:
        return "Pending"
    if status == STATUS_IN_TRANSIT:
        return "In transit"
    if status == STATUS_DELIVERED:
        return "Delivered"
    return "Unknown"


class Order:
    """Mirrors the C++ Order struct exactly."""

    def __init__(self, order_id=0, customer="", source_hub=-1, dest_hub=-1):
        self.order_id = order_id
        self.customer = customer
        self.source_hub = source_hub
        self.dest_hub = dest_hub
        self.status = STATUS_PENDING
