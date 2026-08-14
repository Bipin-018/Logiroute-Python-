import tkinter as tk
from tkinter import ttk, messagebox
import math

from order import Order, STATUS_PENDING, STATUS_IN_TRANSIT, STATUS_DELIVERED, status_name
from circular_queue import CircularQueue
from linked_stack import LinkedStack
from doubly_linked_list import DoublyLinkedList
from order_tree import OrderTree
from graph import Graph

HUB_POS = {
    0:  (390, 245),   # Ratnapark
    1:  (100, 260),   # Kalanki
    2:  (620, 440),   # Koteshwor
    3:  (180, 80),    # Balaju
    4:  (620, 80),    # Chabahil
    5:  (560, 320),   # NewBaneshwor
    6:  (200, 350),   # Kalimati
    7:  (290, 150),   # Thamel
    8:  (510, 130),   # Maharajgunj
    9:  (400, 60),    # Gongabu
    10: (400, 460),   # Satdobato
    11: (300, 430),   # Lagankhel
    12: (700, 260),   # Tinkune
    13: (180, 440),   # Balkhu
    14: (530, 180),   # Gaushala
}

class LogiRouteGUI:
    def __init__(self, root, graph):
        self.root = root
        self.root.title("LogiRoute Kathmandu")
        self.root.geometry("1100x700")
        self.root.configure(bg="#f8fafc")
        
        self.graph = graph
        self.order_queue = CircularQueue(20)
        self.history = OrderTree()
        self.active_route = None
        self.cleared = LinkedStack()
        self.active_order = None
        self.on_delivery = False
        self.next_order_id = 1001
        self.selected_hubs = []
        self.last_path_hubs = None
        self.last_path_total = 0
        self._demo_tree = None

        self.style = ttk.Style()
        self.style.theme_use('clam')
        self.style.configure('TNotebook', background='#f8fafc')
        self.style.configure('TNotebook.Tab', font=('Segoe UI', 10, 'bold'), padding=[10, 5])
        self.style.configure('TButton', font=('Segoe UI', 9), padding=5)
        self.style.configure('TLabel', background='#f8fafc', font=('Segoe UI', 9))
        self.style.configure('TFrame', background='#f8fafc')

        self.notebook = ttk.Notebook(self.root)
        self.notebook.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)

        self._build_map_tab()
        self._build_traffic_tab()
        self._build_order_tab()
        self._build_route_tab()
        self._build_history_tab()
        self._build_backbone_tab()

    def _get_hub_names(self):
        names = []
        for i in range(self.graph.vertex_count()):
            names.append(self.graph.hub_name(i))
        return names

    def _draw_graph_on_canvas(self, canvas, highlight_path=None, old_path=None, mst_edges=None):
        canvas.delete("all")
        canvas.configure(bg="#f1f5f9")
        
        ring_road_edges = {(1,13),(13,1),(13,10),(10,13),(10,2),(2,10),(2,12),(12,2),
                           (12,4),(4,12),(4,9),(9,4),(9,3),(3,9),(3,1),(1,3)}
        
        drawn_edges = set()
        for u in range(15):
            for v in range(15):
                if u != v:
                    w = self.graph.edge_weight(u, v)
                    if w > 0:
                        if (u, v) in drawn_edges or (v, u) in drawn_edges:
                            continue
                        drawn_edges.add((u, v))
                        x1, y1 = HUB_POS[u]
                        x2, y2 = HUB_POS[v]
                        
                        is_ring = (u, v) in ring_road_edges
                        color = "#3b82f6" if is_ring else "#94a3b8"
                        width = 3 if is_ring else 1.5
                        
                        canvas.create_line(x1, y1, x2, y2, fill=color, width=width)
                        mx, my = (x1 + x2) / 2, (y1 + y2) / 2
                        canvas.create_text(mx, my-8, text=str(w), fill="#64748b", font=("Segoe UI", 7))
        
        if mst_edges:
            for (u, v) in mst_edges:
                x1, y1 = HUB_POS[u]
                x2, y2 = HUB_POS[v]
                canvas.create_line(x1, y1, x2, y2, fill="#10b981", width=5)

        if old_path and len(old_path) > 1:
            for i in range(len(old_path) - 1):
                u, v = old_path[i], old_path[i+1]
                x1, y1 = HUB_POS[u]
                x2, y2 = HUB_POS[v]
                canvas.create_line(x1, y1, x2, y2, fill="#ef4444", width=4, dash=(8, 4))

        if highlight_path and len(highlight_path) > 1:
            for i in range(len(highlight_path) - 1):
                u, v = highlight_path[i], highlight_path[i+1]
                x1, y1 = HUB_POS[u]
                x2, y2 = HUB_POS[v]
                canvas.create_line(x1, y1, x2, y2, fill="#f59e0b", width=5)

        for i in range(15):
            if i not in HUB_POS: continue
            x, y = HUB_POS[i]
            fill_color = "#334155"
            if i in self.selected_hubs:
                fill_color = "#ef4444"
            if self.on_delivery and self.active_route:
                curr = self.active_route.get_current()
                if curr and curr.data == i:
                    fill_color = "#f59e0b"
            
            canvas.create_oval(x-18, y-18, x+18, y+18, fill=fill_color, outline="")
            hub_name = self.graph.hub_name(i)
            # Use initials or short name for circle, full name below
            short_name = hub_name[:4]
            canvas.create_text(x, y, text=short_name, fill="white", font=("Segoe UI", 8, "bold"))
            canvas.create_text(x, y+25, text=hub_name, fill="#334155", font=("Segoe UI", 7, "bold"))

    # ================= MAP TAB =================
    def _build_map_tab(self):
        frame = ttk.Frame(self.notebook)
        self.notebook.add(frame, text="🗺 Map")

        top_frame = ttk.Frame(frame)
        top_frame.pack(fill=tk.BOTH, expand=True)

        self.map_canvas = tk.Canvas(top_frame, width=780, height=520, bg="#f1f5f9")
        self.map_canvas.pack(side=tk.LEFT, padx=10, pady=10, fill=tk.BOTH, expand=True)
        self.map_canvas.bind("<Button-1>", self._on_map_click)

        right_frame = ttk.Frame(top_frame, width=250)
        right_frame.pack(side=tk.RIGHT, fill=tk.Y, padx=10, pady=10)

        ttk.Label(right_frame, text="Selected Hubs:", font=('Segoe UI', 10, 'bold')).pack(anchor=tk.W, pady=5)
        self.lbl_selected_hubs = ttk.Label(right_frame, text="None")
        self.lbl_selected_hubs.pack(anchor=tk.W, pady=5)

        self.btn_dispatch_map = ttk.Button(right_frame, text="Dispatch", command=self._dispatch_map)
        self.btn_dispatch_map.pack(fill=tk.X, pady=10)

        self.btn_clear_map = ttk.Button(right_frame, text="Clear Selection", command=self._clear_map_selection)
        self.btn_clear_map.pack(fill=tk.X, pady=5)

        self.lbl_map_result = ttk.Label(right_frame, text="")
        self.lbl_map_result.pack(anchor=tk.W, pady=10)

        self._draw_graph_on_canvas(self.map_canvas)

    def _on_map_click(self, event):
        x, y = event.x, event.y
        clicked_hub = -1
        for i, pos in HUB_POS.items():
            hx, hy = pos
            if math.hypot(x - hx, y - hy) <= 22:
                clicked_hub = i
                break
        
        if clicked_hub != -1:
            if len(self.selected_hubs) >= 2:
                self.selected_hubs = []
            if clicked_hub not in self.selected_hubs:
                self.selected_hubs.append(clicked_hub)
            
            names = [self.graph.hub_name(h) for h in self.selected_hubs]
            self.lbl_selected_hubs.config(text=" -> ".join(names))
            self._draw_graph_on_canvas(self.map_canvas)

    def _clear_map_selection(self):
        self.selected_hubs = []
        self.last_path_hubs = None
        self.last_path_total = 0
        self.lbl_selected_hubs.config(text="None")
        self.lbl_map_result.config(text="")
        self._draw_graph_on_canvas(self.map_canvas)

    def _dispatch_map(self):
        if len(self.selected_hubs) != 2:
            messagebox.showerror("Error", "Please select exactly 2 hubs.")
            return
        
        src, dest = self.selected_hubs
        path, total_time = self.graph.dijkstra(src, dest)
        if not path:
            messagebox.showinfo("Result", "No path found.")
            return

        self.last_path_hubs = path.get_all_hubs()
        self.last_path_total = total_time
        
        self.lbl_map_result.config(text=f"Total time: {total_time} min")
        self._draw_graph_on_canvas(self.map_canvas, highlight_path=self.last_path_hubs)

    # ================= TRAFFIC TAB =================
    def _build_traffic_tab(self):
        frame = ttk.Frame(self.notebook)
        self.notebook.add(frame, text="🚧 Traffic")

        self.traffic_canvas = tk.Canvas(frame, width=780, height=500, bg="#f1f5f9")
        self.traffic_canvas.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)

        bottom_frame = ttk.Frame(frame)
        bottom_frame.pack(fill=tk.X, padx=10, pady=5)

        ttk.Label(bottom_frame, text="Hub A:").grid(row=0, column=0, padx=5, pady=5)
        self.cb_traffic_a = ttk.Combobox(bottom_frame, values=self._get_hub_names(), state="readonly", width=15)
        self.cb_traffic_a.grid(row=0, column=1, padx=5, pady=5)
        if self.cb_traffic_a['values']: self.cb_traffic_a.current(0)

        ttk.Label(bottom_frame, text="Hub B:").grid(row=0, column=2, padx=5, pady=5)
        self.cb_traffic_b = ttk.Combobox(bottom_frame, values=self._get_hub_names(), state="readonly", width=15)
        self.cb_traffic_b.grid(row=0, column=3, padx=5, pady=5)
        if self.cb_traffic_b['values']: self.cb_traffic_b.current(1)

        ttk.Label(bottom_frame, text="New Weight:").grid(row=0, column=4, padx=5, pady=5)
        self.entry_traffic_w = ttk.Entry(bottom_frame, width=8)
        self.entry_traffic_w.grid(row=0, column=5, padx=5, pady=5)

        ttk.Button(bottom_frame, text="Apply Jam", command=self._apply_jam).grid(row=0, column=6, padx=10, pady=5)
        ttk.Button(bottom_frame, text="Reset Traffic", command=self._reset_traffic).grid(row=0, column=7, padx=10, pady=5)

        self.lbl_traffic_result = ttk.Label(bottom_frame, text="", font=('Segoe UI', 10, 'bold'))
        self.lbl_traffic_result.grid(row=1, column=0, columnspan=8, pady=10)

        self._draw_graph_on_canvas(self.traffic_canvas)

    def _apply_jam(self):
        try:
            a_id = self.graph.find_hub_by_name(self.cb_traffic_a.get())
            b_id = self.graph.find_hub_by_name(self.cb_traffic_b.get())
            w = int(self.entry_traffic_w.get())
            
            if a_id == -1 or b_id == -1 or w <= 0:
                raise ValueError
        except ValueError:
            messagebox.showerror("Error", "Invalid input for hubs or weight.")
            return

        self.graph.update_weight(a_id, b_id, w)
        
        old_path = self.last_path_hubs
        old_total = self.last_path_total
        new_path = None
        new_total = 0
        
        if old_path and len(old_path) >= 2:
            src, dest = old_path[0], old_path[-1]
            path_obj, new_total = self.graph.dijkstra(src, dest)
            new_path = path_obj.get_all_hubs() if path_obj else None
            self.lbl_traffic_result.config(text=f"Old: {old_total} min -> New: {new_total} min")
        else:
            self.lbl_traffic_result.config(text="Traffic applied.")

        self._draw_graph_on_canvas(self.traffic_canvas, highlight_path=new_path, old_path=old_path)
        self._draw_graph_on_canvas(self.map_canvas, highlight_path=new_path, old_path=old_path)

    def _reset_traffic(self):
        self.graph.reset_traffic()
        self.lbl_traffic_result.config(text="Traffic reset to default.")
        if self.last_path_hubs and len(self.last_path_hubs) >= 2:
            src, dest = self.last_path_hubs[0], self.last_path_hubs[-1]
            path, total = self.graph.dijkstra(src, dest)
            self.last_path_hubs = path.get_all_hubs() if path else None
            self.last_path_total = total
            self._draw_graph_on_canvas(self.traffic_canvas, highlight_path=self.last_path_hubs)
        else:
            self._draw_graph_on_canvas(self.traffic_canvas)
        self._draw_graph_on_canvas(self.map_canvas, highlight_path=self.last_path_hubs)

    # ================= ORDER TAB =================
    def _build_order_tab(self):
        frame = ttk.Frame(self.notebook)
        self.notebook.add(frame, text="📦 Orders")

        top_frame = ttk.LabelFrame(frame, text="Place Order")
        top_frame.pack(fill=tk.X, padx=10, pady=10)

        ttk.Label(top_frame, text="Customer:").grid(row=0, column=0, padx=5, pady=5)
        self.entry_order_cust = ttk.Entry(top_frame)
        self.entry_order_cust.grid(row=0, column=1, padx=5, pady=5)

        ttk.Label(top_frame, text="Source:").grid(row=0, column=2, padx=5, pady=5)
        self.cb_order_src = ttk.Combobox(top_frame, values=self._get_hub_names(), state="readonly")
        self.cb_order_src.grid(row=0, column=3, padx=5, pady=5)
        
        ttk.Label(top_frame, text="Dest:").grid(row=0, column=4, padx=5, pady=5)
        self.cb_order_dest = ttk.Combobox(top_frame, values=self._get_hub_names(), state="readonly")
        self.cb_order_dest.grid(row=0, column=5, padx=5, pady=5)

        ttk.Button(top_frame, text="Place Order", command=self._place_order).grid(row=0, column=6, padx=10, pady=5)

        mid_frame = ttk.Frame(frame)
        mid_frame.pack(fill=tk.X, padx=10, pady=5)
        ttk.Button(mid_frame, text="Dispatch Next", command=self._dispatch_next_order).pack(side=tk.LEFT)

        bot_frame = ttk.Frame(frame)
        bot_frame.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)

        columns = ('id', 'customer', 'source', 'dest', 'status')
        self.queue_tree = ttk.Treeview(bot_frame, columns=columns, show='headings')
        self.queue_tree.heading('id', text='ID')
        self.queue_tree.heading('customer', text='Customer')
        self.queue_tree.heading('source', text='Source Hub')
        self.queue_tree.heading('dest', text='Dest Hub')
        self.queue_tree.heading('status', text='Status')
        
        self.queue_tree.column('id', width=80)
        self.queue_tree.column('status', width=120)
        
        self.queue_tree.pack(fill=tk.BOTH, expand=True, side=tk.LEFT)
        
        scrollbar = ttk.Scrollbar(bot_frame, orient=tk.VERTICAL, command=self.queue_tree.yview)
        self.queue_tree.configure(yscroll=scrollbar.set)
        scrollbar.pack(side=tk.RIGHT, fill=tk.Y)

    def _place_order(self):
        cust = self.entry_order_cust.get().strip()
        src_name = self.cb_order_src.get()
        dest_name = self.cb_order_dest.get()

        if not cust or not src_name or not dest_name:
            messagebox.showerror("Error", "All fields required.")
            return

        src_id = self.graph.find_hub_by_name(src_name)
        dest_id = self.graph.find_hub_by_name(dest_name)

        if src_id == dest_id:
            messagebox.showerror("Error", "Source and Destination must be different.")
            return

        order = Order(self.next_order_id, cust, src_id, dest_id)
        self.next_order_id += 1

        if self.order_queue.is_full():
            messagebox.showerror("Error", "Order queue is full.")
            return

        self.order_queue.enqueue(order)
        self._refresh_queue_display()

        self.entry_order_cust.delete(0, tk.END)

    def _refresh_queue_display(self):
        for item in self.queue_tree.get_children():
            self.queue_tree.delete(item)
            
        orders = self.order_queue.get_all()
        for o in orders:
            src = self.graph.hub_name(o.source_hub)
            dest = self.graph.hub_name(o.dest_hub)
            self.queue_tree.insert('', tk.END, values=(o.order_id, o.customer, src, dest, status_name(o.status)))

    def _dispatch_next_order(self):
        if self.on_delivery:
            messagebox.showerror("Error", "Driver is currently on a delivery.")
            return
            
        if self.order_queue.is_empty():
            messagebox.showinfo("Info", "No orders in queue.")
            return

        order = self.order_queue.dequeue()
        order.status = STATUS_IN_TRANSIT
        self.active_order = order
        
        path, total = self.graph.dijkstra(order.source_hub, order.dest_hub)
        if not path:
            messagebox.showerror("Error", "No path found for this order!")
            order.status = STATUS_PENDING
            return

        self.active_route = path
        self.active_route.reset_cursor()
            
        self.cleared = LinkedStack()
        self.on_delivery = True
        
        self.last_path_hubs = path.get_all_hubs()
        self.last_path_total = total
        
        self._refresh_queue_display()
        self._refresh_route_display()
        self._draw_graph_on_canvas(self.map_canvas, highlight_path=self.last_path_hubs)
        messagebox.showinfo("Dispatched", f"Dispatched Order {order.order_id}")

    # ================= ROUTE TAB =================
    def _build_route_tab(self):
        frame = ttk.Frame(self.notebook)
        self.notebook.add(frame, text="🚗 Route")

        self.route_canvas = tk.Canvas(frame, width=780, height=150, bg="#f1f5f9")
        self.route_canvas.pack(fill=tk.X, padx=10, pady=10)

        ctrl_frame = ttk.Frame(frame)
        ctrl_frame.pack(fill=tk.X, padx=10, pady=5)

        ttk.Button(ctrl_frame, text="Advance", command=self._route_advance).pack(side=tk.LEFT, padx=5)
        ttk.Button(ctrl_frame, text="Reverse", command=self._route_reverse).pack(side=tk.LEFT, padx=5)
        ttk.Button(ctrl_frame, text="Insert Stop", command=self._route_insert_stop).pack(side=tk.LEFT, padx=5)
        ttk.Button(ctrl_frame, text="Undo to Checkpoint", command=self._route_undo).pack(side=tk.LEFT, padx=5)
        ttk.Button(ctrl_frame, text="Finish Delivery", command=self._route_finish).pack(side=tk.RIGHT, padx=5)

        bot_frame = ttk.Frame(frame)
        bot_frame.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)

        stack_frame = ttk.LabelFrame(bot_frame, text="Cleared Hubs (Stack)")
        stack_frame.pack(side=tk.LEFT, fill=tk.Y, padx=5)
        self.listbox_stack = tk.Listbox(stack_frame, width=30)
        self.listbox_stack.pack(fill=tk.BOTH, expand=True, padx=5, pady=5)

        info_frame = ttk.LabelFrame(bot_frame, text="Order Info")
        info_frame.pack(side=tk.LEFT, fill=tk.BOTH, expand=True, padx=5)
        self.lbl_route_info = ttk.Label(info_frame, text="No active delivery.", font=('Segoe UI', 12))
        self.lbl_route_info.pack(padx=10, pady=20, anchor=tk.W)

    def _refresh_route_display(self):
        self.route_canvas.delete("all")
        self.listbox_stack.delete(0, tk.END)

        if not self.on_delivery or not self.active_route:
            self.lbl_route_info.config(text="No active delivery.")
            self._draw_graph_on_canvas(self.map_canvas)
            return
            
        o = self.active_order
        self.lbl_route_info.config(text=f"Order ID: {o.order_id}\nCustomer: {o.customer}\nStatus: {status_name(o.status)}")

        # Draw Doubly Linked List
        nodes = []
        curr = self.active_route.head
        while curr:
            nodes.append(curr)
            curr = curr.next

        x_start = 50
        y = 75
        box_w = 80
        box_h = 40
        spacing = 40

        for i, node in enumerate(nodes):
            x = x_start + i * (box_w + spacing)
            fill_color = "#334155"
            if node == self.active_route.get_current():
                fill_color = "#f59e0b"
                
            self.route_canvas.create_rectangle(x, y - box_h/2, x + box_w, y + box_h/2, fill=fill_color, outline="")
            
            hub_name = self.graph.hub_name(node.data)
            self.route_canvas.create_text(x + box_w/2, y, text=hub_name[:8], fill="white", font=("Segoe UI", 8, "bold"))
            
            if i < len(nodes) - 1:
                # arrow
                arr_x1 = x + box_w
                arr_x2 = x + box_w + spacing
                self.route_canvas.create_line(arr_x1, y, arr_x2, y, arrow=tk.LAST, fill="#94a3b8", width=2)

        # Update Stack
        items = self.cleared.get_all()
        for it in items:
            self.listbox_stack.insert(tk.END, self.graph.hub_name(it))
            
        self._draw_graph_on_canvas(self.map_canvas, highlight_path=self.last_path_hubs)

    def _route_advance(self):
        if not self.on_delivery: return
        curr = self.active_route.get_current()
        if curr and curr.next:
            self.cleared.push(curr.data)
            self.active_route.move_next()
            self._refresh_route_display()

    def _route_reverse(self):
        if not self.on_delivery: return
        curr = self.active_route.get_current()
        if curr and curr.prev:
            self.active_route.move_prev()
            self._refresh_route_display()

    def _route_undo(self):
        if not self.on_delivery: return
        if self.cleared.is_empty():
            messagebox.showinfo("Info", "No checkpoints to undo.")
            return
            
        val = self.cleared.pop()
        # move cursor back to val
        curr = self.active_route.head
        while curr:
            if curr.data == val:
                self.active_route.current = curr
                break
            curr = curr.next
        self._refresh_route_display()

    def _route_insert_stop(self):
        if not self.on_delivery: return
        
        top = tk.Toplevel(self.root)
        top.title("Insert Stop")
        top.geometry("300x150")
        
        ttk.Label(top, text="After Hub:").grid(row=0, column=0, padx=5, pady=5)
        cb_after = ttk.Combobox(top, values=self._get_hub_names(), state="readonly")
        cb_after.grid(row=0, column=1, padx=5, pady=5)
        
        ttk.Label(top, text="New Hub:").grid(row=1, column=0, padx=5, pady=5)
        cb_new = ttk.Combobox(top, values=self._get_hub_names(), state="readonly")
        cb_new.grid(row=1, column=1, padx=5, pady=5)
        
        def apply_insert():
            h_after = self.graph.find_hub_by_name(cb_after.get())
            h_new = self.graph.find_hub_by_name(cb_new.get())
            if h_after != -1 and h_new != -1:
                self.active_route.insert_after(h_after, h_new)
                self._refresh_route_display()
                top.destroy()
                
        ttk.Button(top, text="Insert", command=apply_insert).grid(row=2, column=0, columnspan=2, pady=10)

    def _route_finish(self):
        if not self.on_delivery: return
        self.active_order.status = STATUS_DELIVERED
        self.history.insert(self.active_order)
        self.on_delivery = False
        self.active_route = None
        self.cleared = LinkedStack()
        self.active_order = None
        messagebox.showinfo("Success", "Delivery finished and added to history.")
        self._refresh_route_display()

    # ================= HISTORY TAB =================
    def _build_history_tab(self):
        frame = ttk.Frame(self.notebook)
        self.notebook.add(frame, text="📋 History")

        self.history_canvas = tk.Canvas(frame, width=780, height=500, bg="#f1f5f9")
        self.history_canvas.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)

        bot_frame = ttk.Frame(frame)
        bot_frame.pack(fill=tk.X, padx=10, pady=5)

        ttk.Button(bot_frame, text="Insert 1001..1015 (Plain BST)", command=self._demo_bst).pack(side=tk.LEFT, padx=5)
        ttk.Button(bot_frame, text="Rebuild with AVL", command=self._demo_avl).pack(side=tk.LEFT, padx=5)

        self.lbl_history_info = ttk.Label(bot_frame, text="Height: 0", font=('Segoe UI', 10, 'bold'))
        self.lbl_history_info.pack(side=tk.LEFT, padx=20)

    def _demo_bst(self):
        self._demo_tree = OrderTree(avl_enabled=False)
        for i in range(1001, 1016):
            o = Order(i, f"Customer{i-1000}", 0, 1)
            o.status = STATUS_DELIVERED
            self._demo_tree.insert(o)
        self._draw_tree_canvas()
        self.lbl_history_info.config(text="Height: 15 (degenerate BST)")

    def _demo_avl(self):
        self._demo_tree = OrderTree(avl_enabled=True)
        for i in range(1001, 1016):
            o = Order(i, f"Customer{i-1000}", 0, 1)
            o.status = STATUS_DELIVERED
            self._demo_tree.insert(o)
        self._draw_tree_canvas()
        self.lbl_history_info.config(text="Height: 4 (AVL balanced)")

    def _compute_tree_positions(self, node, positions, depth=0, counter=[0]):
        if node is None:
            return
        self._compute_tree_positions(node.left, positions, depth + 1, counter)
        positions[id(node)] = (counter[0], depth)
        counter[0] += 1
        self._compute_tree_positions(node.right, positions, depth + 1, counter)

    def _draw_tree_canvas(self):
        self.history_canvas.delete("all")
        if not self._demo_tree or not self._demo_tree.root:
            return

        positions = {}
        self._compute_tree_positions(self._demo_tree.root, positions, 0, [0])

        if not positions:
            return

        max_x = max(p[0] for p in positions.values())
        max_y = max(p[1] for p in positions.values())

        w = self.history_canvas.winfo_width()
        h = self.history_canvas.winfo_height()
        if w <= 1: w = 780
        if h <= 1: h = 500

        pad_x = 40
        pad_y = 40
        
        usable_w = w - 2 * pad_x
        usable_h = h - 2 * pad_y

        scale_x = usable_w / max_x if max_x > 0 else 0
        scale_y = usable_h / max_y if max_y > 0 else 0

        coords = {}
        for nid, (x, y) in positions.items():
            cx = pad_x + x * scale_x
            cy = pad_y + y * scale_y
            coords[nid] = (cx, cy)

        # Draw edges
        def draw_edges(node):
            if not node: return
            p_coord = coords[id(node)]
            if node.left:
                c_coord = coords[id(node.left)]
                self.history_canvas.create_line(p_coord[0], p_coord[1], c_coord[0], c_coord[1], fill="#94a3b8", width=2)
                draw_edges(node.left)
            if node.right:
                c_coord = coords[id(node.right)]
                self.history_canvas.create_line(p_coord[0], p_coord[1], c_coord[0], c_coord[1], fill="#94a3b8", width=2)
                draw_edges(node.right)
        
        draw_edges(self._demo_tree.root)

        # Draw nodes
        def draw_nodes(node):
            if not node: return
            cx, cy = coords[id(node)]
            self.history_canvas.create_oval(cx-18, cy-18, cx+18, cy+18, fill="#334155", outline="")
            self.history_canvas.create_text(cx, cy, text=str(node.data.order_id), fill="white", font=("Segoe UI", 7, "bold"))
            draw_nodes(node.left)
            draw_nodes(node.right)

        draw_nodes(self._demo_tree.root)


    # ================= BACKBONE TAB =================
    def _build_backbone_tab(self):
        frame = ttk.Frame(self.notebook)
        self.notebook.add(frame, text="🔗 Backbone")

        self.backbone_canvas = tk.Canvas(frame, width=780, height=520, bg="#f1f5f9")
        self.backbone_canvas.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)

        bot_frame = ttk.Frame(frame)
        bot_frame.pack(fill=tk.X, padx=10, pady=5)

        ttk.Button(bot_frame, text="Run Kruskal", command=self._run_kruskal).pack(side=tk.LEFT, padx=5)

        self.lbl_mst_info = ttk.Label(bot_frame, text="", font=('Segoe UI', 10, 'bold'))
        self.lbl_mst_info.pack(side=tk.LEFT, padx=20)
        
        self.listbox_mst = tk.Listbox(bot_frame, width=50, height=5)
        self.listbox_mst.pack(side=tk.LEFT, fill=tk.BOTH, expand=True, padx=10)

        self._draw_graph_on_canvas(self.backbone_canvas)

    def _run_kruskal(self):
        mst_edges, total_cost = self.graph.kruskal_mst()
        self.lbl_mst_info.config(text=f"MST Total: {total_cost} min across {len(mst_edges)} edges")
        
        self.listbox_mst.delete(0, tk.END)
        mst_tuples = []
        for e in mst_edges:
            u_name = self.graph.hub_name(e.src)
            v_name = self.graph.hub_name(e.dest)
            self.listbox_mst.insert(tk.END, f"{u_name} -- {v_name} ({e.weight} min)")
            mst_tuples.append((e.src, e.dest))
            
        self._draw_graph_on_canvas(self.backbone_canvas, mst_edges=mst_tuples)
