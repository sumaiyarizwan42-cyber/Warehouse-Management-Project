

#include <iostream>
#include <string>
#include <iomanip>
using namespace std;



// 1. Linked List Node for Products
struct Product {
    int id;
    string name;
    int quantity;
    double price;
    Product* next;
    
    Product(int i, string n, int q, double p) {
        id = i; name = n; quantity = q; price = p; next = nullptr;
    }
};

// 2. Queue Node for Orders
struct Order {
    int orderID;
    string customer;
    int productID;
    int qty;
    Order* next;
    
    Order(int o, string c, int pid, int q) {
        orderID = o; customer = c; productID = pid; qty = q; next = nullptr;
    }
};

// 3. Stack for Undo (max 10 actions)
class Action {
public:
    int productID;
    int oldStock;
    int newStock;
    string type;
};

// 4. Binary Search Tree Node for Categories
struct CategoryNode {
    string name;
    CategoryNode* left;
    CategoryNode* right;
    Product* productHead;  // linked list of products in this category
    
    CategoryNode(string n) {
        name = n; left = right = nullptr; productHead = nullptr;
    }
};



class Warehouse {
private:
    CategoryNode* root;           // BST for categories
    Order* queueFront;            // Queue for orders
    Order* queueRear;
    int orderCounter;
    
    Action actionStack[10];       // Stack for undo
    int stackTop;

    // BST: Insert category
    CategoryNode* insertCategory(CategoryNode* node, string name) {
        if (node == nullptr) return new CategoryNode(name);
        if (name < node->name) node->left = insertCategory(node->left, name);
        else if (name > node->name) node->right = insertCategory(node->right, name);
        return node;
    }

    // BST: Search category
    CategoryNode* findCategory(CategoryNode* node, string name) {
        if (node == nullptr || node->name == name) return node;
        if (name < node->name) return findCategory(node->left, name);
        return findCategory(node->right, name);
    }

    // Linked List: Add product to category
    void addProductToCategory(CategoryNode* cat, int id, string name, int qty, double price) {
        Product* p = new Product(id, name, qty, price);
        p->next = cat->productHead;
        cat->productHead = p;
    }

    // Linked List: Find product by ID
    Product* findProduct(CategoryNode* node, int id) {
        if (node == nullptr) return nullptr;
        
        Product* found = findProduct(node->left, id);
        if (found) return found;
        
        Product* p = node->productHead;
        while (p) {
            if (p->id == id) return p;
            p = p->next;
        }
        
        return findProduct(node->right, id);
    }

    // Stack: Push action for undo
void pushAction(int pid, int oldQ, int newQ, string type) {
    if (stackTop == 9)
        return;

    ++stackTop;
    actionStack[stackTop].productID = pid;
    actionStack[stackTop].oldStock = oldQ;
    actionStack[stackTop].newStock = newQ;
    actionStack[stackTop].type = type;
}

    // Stack: Undo last action
    void undoAction() {
        if (stackTop < 0) {
            cout << "[!] Nothing to undo.\n";
            return;
        }
        Action a = actionStack[stackTop--];
        Product* p = findProduct(root, a.productID);
        if (p) {
            p->quantity = a.oldStock;
            cout << "[UNDO] Restored " << p->name << " stock to " << a.oldStock << "\n";
        }
    }

    // Queue: Add order
    void enqueueOrder(string customer, int pid, int qty) {
        Order* o = new Order(orderCounter++, customer, pid, qty);
        if (queueRear == nullptr) {
            queueFront = queueRear = o;
        } else {
            queueRear->next = o;
            queueRear = o;
        }
        cout << "[OK] Order #" << o->orderID << " added to queue.\n";
    }

    // Queue: Process next order
    void dequeueOrder() {
        if (queueFront == nullptr) {
            cout << "[!] No orders in queue.\n";
            return;
        }
        Order* o = queueFront;
        Product* p = findProduct(root, o->productID);
        
        if (p && p->quantity >= o->qty) {
            p->quantity -= o->qty;
            cout << "[SHIPPED] Order #" << o->orderID << " for " << o->customer << "\n";
        } else {
            cout << "[FAILED] Order #" << o->orderID << " - Out of stock!\n";
        }
        
        queueFront = queueFront->next;
        if (queueFront == nullptr) queueRear = nullptr;
        delete o;
    }

    // Display all categories (BST inorder) + products
    void showAll(CategoryNode* node) {
        if (node == nullptr) return;
        showAll(node->left);
        cout << "\n[Category: " << node->name << "]\n";
        Product* p = node->productHead;
        if (!p) {
            cout << "  (No products)\n";
        } else {
            while (p) {
                cout << "  ID:" << p->id << " | " << p->name 
                     << " | Qty:" << p->quantity << " | $" << p->price << "\n";
                p = p->next;
            }
        }
        showAll(node->right);
    }

public:
    Warehouse() {
        root = nullptr;
        queueFront = queueRear = nullptr;
        orderCounter = 1;
        stackTop = -1;
    }

    void addCategory() {
        string name;
        cout << "Enter category name: ";
        cin.ignore(); getline(cin, name);
        root = insertCategory(root, name);
        cout << "[OK] Category added.\n";
    }

    void addProduct() {
        string catName;
        cout << "Enter category name: "; cin.ignore(); getline(cin, catName);
        
        CategoryNode* cat = findCategory(root, catName);
        if (!cat) {
            cout << "[!] Category not found. Creating it now.\n";
            cat = insertCategory(root, catName);
            root = cat;
        }
        
        int id, qty; double price;
        string name;
        cout << "Enter Product ID: "; cin >> id;
        cout << "Enter Product name: "; cin.ignore(); getline(cin, name);
        cout << "Enter Quantity: "; cin >> qty;
        cout << "Enter Price: $"; cin >> price;
        
        if (findProduct(root, id)) {
            cout << "[ERROR] Product ID already exists!\n";
            return;
        }
        
        addProductToCategory(cat, id, name, qty, price);
        cout << "[OK] Product added.\n";
    }

    void viewInventory() {
        if (!root) {
            cout << "[!] Empty warehouse.\n";
            return;
        }
        cout << "\n=== WAREHOUSE INVENTORY ===\n";
        showAll(root);
        
    }

    void placeOrder() {
        string customer;
        int pid, qty;
        cout << "Enter customer name: "; cin.ignore(); getline(cin, customer);
        cout << "Enter Product ID: "; cin >> pid;
        cout << "Enter Quantity: "; cin >> qty;
        
        Product* p = findProduct(root, pid);
        if (!p) {
            cout << "[ERROR] Product not found!\n";
            return;
        }
        if (p->quantity < qty) {
            cout << "[ERROR] Not enough stock! Available: " << p->quantity << "\n";
            return;
        }
        
        enqueueOrder(customer, pid, qty);
    }

    void processOrder() {
        dequeueOrder();
    }

    void viewOrders() {
        if (!queueFront) {
            cout << "[!] No pending orders.\n";
            return;
        }
        cout << "\n=== PENDING ORDERS ===\n";
        Order* o = queueFront;
        while (o) {
            cout << "Order #" << o->orderID << " | " << o->customer 
                 << " | Product:" << o->productID << " | Qty:" << o->qty << "\n";
            o = o->next;
        }
        cout << "======================\n";
    }

    void updateStock() {
        int pid, delta;
        cout << "Enter Product ID: "; cin >> pid;
        cout << "Enter change (+ to add, - to remove): "; cin >> delta;
        
        Product* p = findProduct(root, pid);
        if (!p) {
            cout << "[ERROR] Product not found!\n";
            return;
        }
        
        int oldQ = p->quantity;
        int newQ = oldQ + delta;
        if (newQ < 0) {
            cout << "[ERROR] Stock cannot be negative!\n";
            return;
        }
        
        pushAction(pid, oldQ, newQ, "stock update");
        p->quantity = newQ;
        cout << "[OK] Stock updated: " << oldQ << " -> " << newQ << "\n";
    }

    void undo() {
        undoAction();
    }

    void lowStock() {
        int threshold;
        cout << "Show items with stock <= ?: "; cin >> threshold;
        cout << "\n=== LOW STOCK ALERTS ===\n";
        bool found = false;
        
        auto checkNode = [&](auto&& self, CategoryNode* node) -> void {
            if (!node) return;
            self(self, node->left);
            Product* p = node->productHead;
            while (p) {
                if (p->quantity <= threshold) {
                    cout << "[ALERT] " << p->name << " (ID:" << p->id 
                         << ") has only " << p->quantity << " left!\n";
                    found = true;
                }
                p = p->next;
            }
            self(self, node->right);
        };
        checkNode(checkNode, root);
        
        if (!found) cout << "No low stock items.\n";
        cout << "========================\n";
    }

    void menu() {
        cout << "\n================================\n";
        cout << "   WAREHOUSE SYSTEM \n";
        cout << "================================\n";
        cout << " 1. Add Category\n";
        cout << " 2. Add Product\n";
        cout << " 3. View Inventory\n";
        cout << " 4. Place Order\n";
        cout << " 5. Process Order\n";
        cout << " 6. View Pending Orders\n";
        cout << " 7. Update Stock\n";
        cout << " 8. Undo Last Stock Change\n";
        cout << " 9. Low Stock Alert\n";
        cout << " 0. Exit\n";
        cout << "================================\n";
    }

    void run() {
        // Menu printed ONLY ONCE at the start
        menu();
        
        int choice;
        while (true) {
            cout << "\nEnter your choice (0-9): ";
            cin >> choice;
            
            switch (choice) {
                case 1: addCategory(); break;
                case 2: addProduct(); break;
                case 3: viewInventory(); break;
                case 4: placeOrder(); break;
                case 5: processOrder(); break;
                case 6: viewOrders(); break;
                case 7: updateStock(); break;
                case 8: undo(); break;
                case 9: lowStock(); break;
                case 0: cout << "Goodbye!\n"; return;
                default: cout << "[!] Invalid choice. Try again.\n";
            }
        }
    }
};

int main() {
    Warehouse app;
    app.run();
    return 0;
}
