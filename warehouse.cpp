#include <iostream>
#include <string>
#include <stdexcept>
#include <limits>

using namespace std;

// ─────────────────────────────────────────────
//  NODE FOR LINKED LIST (Item inside a category)
// ─────────────────────────────────────────────
class ItemNode {
public:
    string name;
    int    quantity;
    double price;
    ItemNode* next;

    ItemNode(string n, int q, double p)
        : name(n), quantity(q), price(p), next(nullptr) {}
};

// ─────────────────────────────────────────────
//  LINKED LIST  –  items inside one category
// ─────────────────────────────────────────────
class ItemList {
private:
    ItemNode* head;

public:
    ItemList() : head(nullptr) {}

    ~ItemList() {
        ItemNode* cur = head;
        while (cur) {
            ItemNode* nxt = cur->next;
            delete cur;
            cur = nxt;
        }
    }

    void addItem(string name, int qty, double price) {
        ItemNode* node = new ItemNode(name, qty, price);
        if (!head) { head = node; return; }
        ItemNode* cur = head;
        while (cur->next) cur = cur->next;
        cur->next = node;
    }

    // returns pointer so caller can modify quantity
    ItemNode* findItem(string name) {
        ItemNode* cur = head;
        while (cur) {
            if (cur->name == name) return cur;
            cur = cur->next;
        }
        return nullptr;
    }

    void removeItem(string name) {
        if (!head) return;
        if (head->name == name) {
            ItemNode* tmp = head;
            head = head->next;
            delete tmp;
            return;
        }
        ItemNode* cur = head;
        while (cur->next && cur->next->name != name) cur = cur->next;
        if (cur->next) {
            ItemNode* tmp = cur->next;
            cur->next = tmp->next;
            delete tmp;
        }
    }

    void display() {
        if (!head) { cout << "      (no items)\n"; return; }
        ItemNode* cur = head;
        int i = 1;
        while (cur) {
            cout << "      " << i++ << ". " << cur->name
                 << "  |  Qty: " << cur->quantity
                 << "  |  Price: $" << cur->price << "\n";
            cur = cur->next;
        }
    }

    ItemNode* getHead() { return head; }
};

// ─────────────────────────────────────────────
//  TREE NODE  –  one product category
// ─────────────────────────────────────────────
class CategoryNode {
public:
    string   categoryName;
    ItemList items;
    CategoryNode* left;
    CategoryNode* right;

    CategoryNode(string name)
        : categoryName(name), left(nullptr), right(nullptr) {}
};

// ─────────────────────────────────────────────
//  BST  –  organises categories alphabetically
// ─────────────────────────────────────────────
class CategoryTree {
private:
    CategoryNode* root;

    CategoryNode* insert(CategoryNode* node, string name) {
        if (!node) return new CategoryNode(name);
        if (name < node->categoryName) node->left  = insert(node->left,  name);
        else if (name > node->categoryName) node->right = insert(node->right, name);
        return node;
    }

    CategoryNode* find(CategoryNode* node, string name) {
        if (!node) return nullptr;
        if (name == node->categoryName) return node;
        if (name  < node->categoryName) return find(node->left,  name);
        return find(node->right, name);
    }

    void displayAll(CategoryNode* node) {
        if (!node) return;
        displayAll(node->left);
        cout << "  [" << node->categoryName << "]\n";
        node->items.display();
        displayAll(node->right);
    }

    void collectCategories(CategoryNode* node, string arr[], int& idx) {
        if (!node) return;
        collectCategories(node->left, arr, idx);
        arr[idx++] = node->categoryName;
        collectCategories(node->right, arr, idx);
    }

    CategoryNode* deleteNode(CategoryNode* node, string name) {
        if (!node) return nullptr;
        if (name < node->categoryName) {
            node->left = deleteNode(node->left, name);
        } else if (name > node->categoryName) {
            node->right = deleteNode(node->right, name);
        } else {
            if (!node->left) {
                CategoryNode* tmp = node->right;
                delete node;
                return tmp;
            }
            if (!node->right) {
                CategoryNode* tmp = node->left;
                delete node;
                return tmp;
            }
            // find in-order successor
            CategoryNode* succ = node->right;
            while (succ->left) succ = succ->left;
            node->categoryName = succ->categoryName;
            // move items
            ItemNode* cur = succ->items.getHead();
            while (cur) {
                node->items.addItem(cur->name, cur->quantity, cur->price);
                cur = cur->next;
            }
            node->right = deleteNode(node->right, succ->categoryName);
        }
        return node;
    }

public:
    CategoryTree() : root(nullptr) {}

    void addCategory(string name) {
        if (find(root, name)) { cout << "  Category already exists.\n"; return; }
        root = insert(root, name);
    }

    CategoryNode* getCategory(string name) { return find(root, name); }

    void removeCategory(string name) { root = deleteNode(root, name); }

    void showAll() { displayAll(root); }

    void listCategories(string arr[], int& count) {
        count = 0;
        collectCategories(root, arr, count);
    }
};

// ─────────────────────────────────────────────
//  STACK  –  undo last inventory change
// ─────────────────────────────────────────────
struct UndoRecord {
    string action;      // "ADD_ITEM" | "UPDATE_QTY" | "REMOVE_ITEM"
    string category;
    string itemName;
    int    oldQty;
    double oldPrice;
};

class UndoStack {
private:
    static const int MAX = 50;
    UndoRecord data[MAX];
    int        top;

public:
    UndoStack() : top(-1) {}

    void push(UndoRecord rec) {
        if (top == MAX - 1) { cout << "  Undo history full.\n"; return; }
        data[++top] = rec;
    }

    UndoRecord pop() {
        if (top == -1) throw runtime_error("Nothing to undo.");
        return data[top--];
    }

    int isEmpty() { return top == -1; }
};

// ─────────────────────────────────────────────
//  ORDER NODE  –  single customer order
// ─────────────────────────────────────────────
class OrderNode {
public:
    string    customerName;
    string    category;
    string    itemName;
    int       requestedQty;
    OrderNode* next;

    OrderNode(string c, string cat, string item, int qty)
        : customerName(c), category(cat), itemName(item),
          requestedQty(qty), next(nullptr) {}
};

// ─────────────────────────────────────────────
//  QUEUE  –  holds pending orders (FIFO)
// ─────────────────────────────────────────────
class OrderQueue {
private:
    OrderNode* front;
    OrderNode* rear;
    int        size;

public:
    OrderQueue() : front(nullptr), rear(nullptr), size(0) {}

    ~OrderQueue() {
        while (front) {
            OrderNode* tmp = front;
            front = front->next;
            delete tmp;
        }
    }

    void enqueue(string customer, string cat, string item, int qty) {
        OrderNode* node = new OrderNode(customer, cat, item, qty);
        if (!rear) { front = rear = node; }
        else       { rear->next = node; rear = node; }
        size++;
    }

    // process one order against the tree
    void processNext(CategoryTree& tree) {
        if (!front) { cout << "  No pending orders.\n"; return; }
        OrderNode* order = front;
        front = front->next;
        if (!front) rear = nullptr;
        size--;

        cout << "\n  Processing order for: " << order->customerName << "\n";
        CategoryNode* cat = tree.getCategory(order->category);
        if (!cat) {
            cout << "  FAILED – category '" << order->category << "' not found.\n";
            delete order; return;
        }
        ItemNode* item = cat->items.findItem(order->itemName);
        if (!item) {
            cout << "  FAILED – item '" << order->itemName << "' not found.\n";
            delete order; return;
        }
        if (item->quantity < order->requestedQty) {
            cout << "  FAILED – only " << item->quantity << " units available.\n";
            delete order; return;
        }
        item->quantity -= order->requestedQty;
        cout << "  SUCCESS – dispatched " << order->requestedQty
             << " x " << order->itemName << "\n";
        delete order;
    }

    void showAll() {
        if (!front) { cout << "  Queue is empty.\n"; return; }
        OrderNode* cur = front;
        int i = 1;
        while (cur) {
            cout << "  " << i++ << ". " << cur->customerName
                 << " wants " << cur->requestedQty
                 << " x " << cur->itemName
                 << " [" << cur->category << "]\n";
            cur = cur->next;
        }
    }

    int getSize() { return size; }
};

// ─────────────────────────────────────────────
//  WAREHOUSE  –  ties everything together
// ─────────────────────────────────────────────
class Warehouse {
private:
    CategoryTree tree;
    OrderQueue   queue;
    UndoStack    undoStack;

    // ── helpers ──────────────────────────────
    void clearInput() {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }

    string getLine(string prompt) {
        string val;
        cout << prompt;
        getline(cin, val);
        return val;
    }

    int getInt(string prompt) {
        int val;
        while (1) {
            cout << prompt;
            if (cin >> val && val >= 0) { clearInput(); return val; }
            cout << "  Invalid input. Enter a non-negative number.\n";
            clearInput();
        }
    }

    double getDouble(string prompt) {
        double val;
        while (1) {
            cout << prompt;
            if (cin >> val && val >= 0) { clearInput(); return val; }
            cout << "  Invalid input. Enter a non-negative number.\n";
            clearInput();
        }
    }

    void divider() { cout << "\n  ─────────────────────────────────────\n"; }

    // ── menu handlers ─────────────────────────
    void handleAddCategory() {
        divider();
        string name = getLine("  Enter category name: ");
        if (name.empty()) { cout << "  Name cannot be empty.\n"; return; }
        tree.addCategory(name);
        cout << "  Category '" << name << "' added.\n";
    }

    void handleAddItem() {
        divider();
        string cat  = getLine("  Enter category name: ");
        CategoryNode* node = tree.getCategory(cat);
        if (!node) { cout << "  Category not found.\n"; return; }

        string item = getLine("  Enter item name: ");
        if (item.empty()) { cout << "  Name cannot be empty.\n"; return; }
        if (node->items.findItem(item)) { cout << "  Item already exists in this category.\n"; return; }

        int    qty   = getInt   ("  Enter quantity: ");
        double price = getDouble("  Enter price ($): ");

        UndoRecord rec;
        rec.action   = "ADD_ITEM";
        rec.category = cat;
        rec.itemName = item;
        rec.oldQty   = 0;
        rec.oldPrice = 0;
        undoStack.push(rec);

        node->items.addItem(item, qty, price);
        cout << "  Item '" << item << "' added to '" << cat << "'.\n";
    }

    void handleUpdateItem() {
        divider();
        string cat  = getLine("  Enter category name: ");
        CategoryNode* node = tree.getCategory(cat);
        if (!node) { cout << "  Category not found.\n"; return; }

        string item = getLine("  Enter item name: ");
        ItemNode* it = node->items.findItem(item);
        if (!it) { cout << "  Item not found.\n"; return; }

        cout << "  Current quantity: " << it->quantity << "  |  price: $" << it->price << "\n";
        int    newQty   = getInt   ("  New quantity: ");
        double newPrice = getDouble("  New price ($): ");

        UndoRecord rec;
        rec.action   = "UPDATE_QTY";
        rec.category = cat;
        rec.itemName = item;
        rec.oldQty   = it->quantity;
        rec.oldPrice = it->price;
        undoStack.push(rec);

        it->quantity = newQty;
        it->price    = newPrice;
        cout << "  Item updated.\n";
    }

    void handleRemoveItem() {
        divider();
        string cat  = getLine("  Enter category name: ");
        CategoryNode* node = tree.getCategory(cat);
        if (!node) { cout << "  Category not found.\n"; return; }

        string item = getLine("  Enter item name: ");
        ItemNode* it = node->items.findItem(item);
        if (!it) { cout << "  Item not found.\n"; return; }

        UndoRecord rec;
        rec.action   = "REMOVE_ITEM";
        rec.category = cat;
        rec.itemName = item;
        rec.oldQty   = it->quantity;
        rec.oldPrice = it->price;
        undoStack.push(rec);

        node->items.removeItem(item);
        cout << "  Item removed.\n";
    }

    void handleUndo() {
        divider();
        if (undoStack.isEmpty()) { cout << "  Nothing to undo.\n"; return; }
        UndoRecord rec = undoStack.pop();
        CategoryNode* node = tree.getCategory(rec.category);

        if (rec.action == "ADD_ITEM") {
            if (node) node->items.removeItem(rec.itemName);
            cout << "  Undone: removed '" << rec.itemName << "' from '" << rec.category << "'.\n";
        }
        else if (rec.action == "UPDATE_QTY") {
            if (node) {
                ItemNode* it = node->items.findItem(rec.itemName);
                if (it) { it->quantity = rec.oldQty; it->price = rec.oldPrice; }
            }
            cout << "  Undone: restored '" << rec.itemName << "' to qty=" << rec.oldQty
                 << " price=$" << rec.oldPrice << ".\n";
        }
        else if (rec.action == "REMOVE_ITEM") {
            if (node) node->items.addItem(rec.itemName, rec.oldQty, rec.oldPrice);
            cout << "  Undone: restored '" << rec.itemName << "' in '" << rec.category << "'.\n";
        }
    }

    void handlePlaceOrder() {
        divider();
        string customer = getLine("  Customer name: ");
        string cat      = getLine("  Category: ");
        string item     = getLine("  Item name: ");
        int    qty      = getInt ("  Quantity wanted: ");
        queue.enqueue(customer, cat, item, qty);
        cout << "  Order placed. Queue size: " << queue.getSize() << "\n";
    }

    void handleProcessOrder() {
        divider();
        queue.processNext(tree);
    }

    void handleViewOrders() {
        divider();
        cout << "  Pending Orders (" << queue.getSize() << "):\n";
        queue.showAll();
    }

    void handleViewInventory() {
        divider();
        cout << "  Full Inventory:\n\n";
        tree.showAll();
    }

    void handleRemoveCategory() {
        divider();
        string cat = getLine("  Enter category name to remove: ");
        CategoryNode* node = tree.getCategory(cat);
        if (!node) { cout << "  Category not found.\n"; return; }
        tree.removeCategory(cat);
        cout << "  Category '" << cat << "' removed.\n";
    }

    void handleSearchItem() {
        divider();
        string cat  = getLine("  Enter category to search in: ");
        CategoryNode* node = tree.getCategory(cat);
        if (!node) { cout << "  Category not found.\n"; return; }
        string item = getLine("  Enter item name: ");
        ItemNode* it = node->items.findItem(item);
        if (!it) { cout << "  Item not found.\n"; return; }
        cout << "  Found: " << it->name
             << "  |  Qty: " << it->quantity
             << "  |  Price: $" << it->price << "\n";
    }

public:
    void run() {
        cout << "\n"
             << "  ╔══════════════════════════════════════╗\n"
             << "  ║     WAREHOUSE MANAGEMENT SYSTEM      ║\n"
             << "  ╚══════════════════════════════════════╝\n";

        int choice = -1;
        while (choice != 0) {
            cout << "\n"
                 << "  ┌────────────────────────────────────┐\n"
                 << "  │            MAIN MENU               │\n"
                 << "  ├────────────────────────────────────┤\n"
                 << "  │  INVENTORY                         │\n"
                 << "  │   1. Add Category                  │\n"
                 << "  │   2. Add Item to Category          │\n"
                 << "  │   3. Update Item (qty & price)     │\n"
                 << "  │   4. Remove Item                   │\n"
                 << "  │   5. Remove Category               │\n"
                 << "  │   6. View All Inventory            │\n"
                 << "  │   7. Search Item                   │\n"
                 << "  │   8. Undo Last Change              │\n"
                 << "  ├────────────────────────────────────┤\n"
                 << "  │  ORDERS                            │\n"
                 << "  │   9. Place New Order               │\n"
                 << "  │  10. Process Next Order            │\n"
                 << "  │  11. View Pending Orders           │\n"
                 << "  ├────────────────────────────────────┤\n"
                 << "  │   0. Exit                          │\n"
                 << "  └────────────────────────────────────┘\n"
                 << "  Enter choice: ";

            if (!(cin >> choice)) { clearInput(); continue; }
            clearInput();

            switch (choice) {
                case 1:  handleAddCategory();    break;
                case 2:  handleAddItem();         break;
                case 3:  handleUpdateItem();      break;
                case 4:  handleRemoveItem();      break;
                case 5:  handleRemoveCategory();  break;
                case 6:  handleViewInventory();   break;
                case 7:  handleSearchItem();      break;
                case 8:  handleUndo();            break;
                case 9:  handlePlaceOrder();      break;
                case 10: handleProcessOrder();    break;
                case 11: handleViewOrders();      break;
                case 0:  cout << "\n  Goodbye!\n\n"; break;
                default: cout << "  Invalid choice.\n";
            }
        }
    }
};

// ─────────────────────────────────────────────
//  ENTRY POINT
// ─────────────────────────────────────────────
int main() {
    Warehouse wh;
    wh.run();
    return 0;
}