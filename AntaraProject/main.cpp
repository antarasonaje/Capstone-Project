/*
 * main.cpp - C++ UI & Logic Layer
 *
 * Provides a menu-driven CLI for the Hybrid Inventory Manager.
 * Calls into the C data layer via extern "C" linkage.
 *
 * Features:
 *   - Add / View / Update / Delete / List items
 *   - Search by name (case-insensitive)
 *   - Sort by price or quantity (STL)
 *   - Auto-increment ID
 *   - Input validation
 *   - Formatted table output
 */

#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <algorithm>
#include <limits>
#include <cstring>

/* ─── C interop ─────────────────────────────────────────────────────── */
extern "C" {
#include "inventory.h"
}

/* ─── ANSI colour helpers (Windows 10+ / Linux / macOS) ─────────────── */
namespace clr {
    const char* RESET  = "\033[0m";
    const char* BOLD   = "\033[1m";
    const char* RED    = "\033[91m";
    const char* GREEN  = "\033[92m";
    const char* YELLOW = "\033[93m";
    const char* CYAN   = "\033[96m";
    const char* MAGENTA= "\033[95m";
    const char* DIM    = "\033[2m";
}

/* ─── InventoryManager class ────────────────────────────────────────── */
class InventoryManager {
public:
    void run();

private:
    /* Menu actions */
    void addItem();
    void viewItem();
    void updateItem();
    void deleteItem();
    void listAllItems();
    void searchByName();
    void sortItems();

    /* Helpers */
    void showMenu() const;
    void printHeader() const;
    void printTableHeader() const;
    void printTableRow(const Item& item) const;
    void printTableFooter(int count) const;
    void printSeparator() const;

    /* Input helpers with validation */
    int    readInt(const std::string& prompt) const;
    float  readFloat(const std::string& prompt) const;
    std::string readString(const std::string& prompt, size_t maxLen) const;
    void   pressEnterToContinue() const;
    void   clearInput() const;

    /* Error message translation */
    std::string errorMessage(int code) const;
};

/* ═══════════════════════════════════════════════════════════════════════
 *  Main entry point
 * ═══════════════════════════════════════════════════════════════════════ */
int main() {
#ifdef _WIN32
    /* Enable ANSI escape codes on Windows */
    system("chcp 65001 > nul 2>&1");
    system(""); /* triggers ANSI processing */
#endif
    InventoryManager mgr;
    mgr.run();
    return 0;
}

/* ═══════════════════════════════════════════════════════════════════════
 *  InventoryManager implementation
 * ═══════════════════════════════════════════════════════════════════════ */

void InventoryManager::run() {
    printHeader();
    bool running = true;
    while (running) {
        showMenu();
        int choice = readInt("  Select option");
        std::cout << "\n";

        switch (choice) {
            case 1: addItem();      break;
            case 2: viewItem();     break;
            case 3: updateItem();   break;
            case 4: deleteItem();   break;
            case 5: listAllItems(); break;
            case 6: searchByName(); break;
            case 7: sortItems();    break;
            case 8:
                std::cout << clr::GREEN << "  Goodbye!\n" << clr::RESET;
                running = false;
                break;
            default:
                std::cout << clr::RED << "  Invalid option.\n" << clr::RESET;
                break;
        }
    }
}

/* ─── Menu display ──────────────────────────────────────────────────── */

void InventoryManager::printHeader() const {
    std::cout << "\n";
    std::cout << clr::CYAN << clr::BOLD;
    std::cout << "  ╔══════════════════════════════════════════════╗\n";
    std::cout << "  ║       HYBRID INVENTORY MANAGER v1.0         ║\n";
    std::cout << "  ║       C Data Layer  +  C++ UI Layer         ║\n";
    std::cout << "  ╚══════════════════════════════════════════════╝\n";
    std::cout << clr::RESET << "\n";
}

void InventoryManager::showMenu() const {
    std::cout << clr::BOLD << "\n  ┌─────────────── MAIN MENU ───────────────┐\n";
    std::cout << "  │                                          │\n";
    std::cout << "  │   " << clr::CYAN << "1." << clr::RESET << clr::BOLD << "  Add Item                         │\n";
    std::cout << "  │   " << clr::CYAN << "2." << clr::RESET << clr::BOLD << "  View Item by ID                  │\n";
    std::cout << "  │   " << clr::CYAN << "3." << clr::RESET << clr::BOLD << "  Update Item                      │\n";
    std::cout << "  │   " << clr::CYAN << "4." << clr::RESET << clr::BOLD << "  Delete Item                      │\n";
    std::cout << "  │   " << clr::CYAN << "5." << clr::RESET << clr::BOLD << "  List All Items                   │\n";
    std::cout << "  │   " << clr::CYAN << "6." << clr::RESET << clr::BOLD << "  Search by Name                   │\n";
    std::cout << "  │   " << clr::CYAN << "7." << clr::RESET << clr::BOLD << "  Sort Items                       │\n";
    std::cout << "  │   " << clr::RED  << "8." << clr::RESET << clr::BOLD << "  Exit                             │\n";
    std::cout << "  │                                          │\n";
    std::cout << "  └──────────────────────────────────────────┘\n" << clr::RESET;
}

/* ─── Table formatting ──────────────────────────────────────────────── */

void InventoryManager::printSeparator() const {
    std::cout << "  " << clr::DIM
              << "+------+------------------------------------------+----------+-----------+"
              << clr::RESET << "\n";
}

void InventoryManager::printTableHeader() const {
    printSeparator();
    std::cout << "  " << clr::BOLD
              << "| " << std::setw(4)  << "ID"   << " "
              << "| " << std::left << std::setw(40) << "Name" << std::right << " "
              << "| " << std::setw(8)  << "Qty"   << " "
              << "| " << std::setw(9)  << "Price"  << " |"
              << clr::RESET << "\n";
    printSeparator();
}

void InventoryManager::printTableRow(const Item& item) const {
    std::cout << "  "
              << "| " << clr::CYAN << std::setw(4) << item.id << clr::RESET << " "
              << "| " << std::left << std::setw(40) << item.name << std::right << " "
              << "| " << std::setw(8) << item.quantity << " "
              << "| " << clr::GREEN << "$" << std::fixed << std::setprecision(2) << std::setw(8) << item.price << clr::RESET << " |\n";
}

void InventoryManager::printTableFooter(int count) const {
    printSeparator();
    std::cout << "  " << clr::DIM << "  " << count << " item(s) displayed" << clr::RESET << "\n";
}

/* ─── Add Item ──────────────────────────────────────────────────────── */

void InventoryManager::addItem() {
    std::cout << clr::BOLD << clr::CYAN << "  ── Add New Item ──\n" << clr::RESET;

    /* Auto-increment ID */
    int nextId = get_next_id();
    if (nextId < 0) {
        std::cout << clr::RED << "  Error reading inventory file.\n" << clr::RESET;
        pressEnterToContinue();
        return;
    }
    std::cout << clr::DIM << "  (Auto-assigned ID: " << nextId << ")\n" << clr::RESET;

    std::string name = readString("  Item name", MAX_NAME_LEN - 1);
    int qty          = readInt("  Quantity");
    if (qty < 0) { std::cout << clr::RED << "  Quantity cannot be negative.\n" << clr::RESET; pressEnterToContinue(); return; }
    float price      = readFloat("  Price");
    if (price < 0) { std::cout << clr::RED << "  Price cannot be negative.\n" << clr::RESET; pressEnterToContinue(); return; }

    /* Build the C struct */
    Item item;
    std::memset(&item, 0, sizeof(Item));
    item.id       = nextId;
    std::strncpy(item.name, name.c_str(), MAX_NAME_LEN - 1);
    item.name[MAX_NAME_LEN - 1] = '\0';
    item.quantity  = qty;
    item.price     = price;
    item.is_deleted = 0;

    int rc = add_item(item);
    if (rc == INV_SUCCESS) {
        std::cout << clr::GREEN << "\n  ✓ Item added successfully (ID " << nextId << ").\n" << clr::RESET;
    } else {
        std::cout << clr::RED << "\n  ✗ Failed: " << errorMessage(rc) << "\n" << clr::RESET;
    }
    pressEnterToContinue();
}

/* ─── View Item ─────────────────────────────────────────────────────── */

void InventoryManager::viewItem() {
    std::cout << clr::BOLD << clr::CYAN << "  ── View Item ──\n" << clr::RESET;
    int id = readInt("  Enter Item ID");

    Item item;
    int rc = get_item_by_id(id, &item);
    if (rc == INV_SUCCESS) {
        printTableHeader();
        printTableRow(item);
        printTableFooter(1);
    } else {
        std::cout << clr::RED << "  ✗ " << errorMessage(rc) << "\n" << clr::RESET;
    }
    pressEnterToContinue();
}

/* ─── Update Item ───────────────────────────────────────────────────── */

void InventoryManager::updateItem() {
    std::cout << clr::BOLD << clr::CYAN << "  ── Update Item ──\n" << clr::RESET;
    int id = readInt("  Enter Item ID to update");

    /* Show current values */
    Item current;
    int rc = get_item_by_id(id, &current);
    if (rc != INV_SUCCESS) {
        std::cout << clr::RED << "  ✗ " << errorMessage(rc) << "\n" << clr::RESET;
        pressEnterToContinue();
        return;
    }
    std::cout << clr::DIM << "  Current values:\n" << clr::RESET;
    printTableHeader();
    printTableRow(current);
    printSeparator();

    std::cout << clr::YELLOW << "  Enter new values (or press Enter to keep current):\n" << clr::RESET;

    /* Name */
    std::string newName = readString("  New name [" + std::string(current.name) + "]", MAX_NAME_LEN - 1);
    if (newName.empty()) newName = current.name;

    /* Quantity */
    std::string qtyStr;
    std::cout << "  New quantity [" << current.quantity << "]: ";
    std::getline(std::cin, qtyStr);
    int newQty = current.quantity;
    if (!qtyStr.empty()) {
        try { newQty = std::stoi(qtyStr); } catch (...) {
            std::cout << clr::RED << "  Invalid number, keeping current.\n" << clr::RESET;
        }
    }

    /* Price */
    std::string priceStr;
    std::cout << "  New price [" << std::fixed << std::setprecision(2) << current.price << "]: ";
    std::getline(std::cin, priceStr);
    float newPrice = current.price;
    if (!priceStr.empty()) {
        try { newPrice = std::stof(priceStr); } catch (...) {
            std::cout << clr::RED << "  Invalid number, keeping current.\n" << clr::RESET;
        }
    }

    /* Build updated struct */
    Item updated;
    std::memset(&updated, 0, sizeof(Item));
    updated.id = id;
    std::strncpy(updated.name, newName.c_str(), MAX_NAME_LEN - 1);
    updated.name[MAX_NAME_LEN - 1] = '\0';
    updated.quantity  = newQty;
    updated.price     = newPrice;
    updated.is_deleted = 0;

    rc = update_item(id, updated);
    if (rc == INV_SUCCESS) {
        std::cout << clr::GREEN << "\n  ✓ Item updated successfully.\n" << clr::RESET;
    } else {
        std::cout << clr::RED << "\n  ✗ Failed: " << errorMessage(rc) << "\n" << clr::RESET;
    }
    pressEnterToContinue();
}

/* ─── Delete Item ───────────────────────────────────────────────────── */

void InventoryManager::deleteItem() {
    std::cout << clr::BOLD << clr::CYAN << "  ── Delete Item ──\n" << clr::RESET;
    int id = readInt("  Enter Item ID to delete");

    /* Confirm */
    std::cout << clr::YELLOW << "  Are you sure? (y/n): " << clr::RESET;
    std::string confirm;
    std::getline(std::cin, confirm);
    if (confirm != "y" && confirm != "Y") {
        std::cout << clr::DIM << "  Cancelled.\n" << clr::RESET;
        pressEnterToContinue();
        return;
    }

    int rc = delete_item(id);
    if (rc == INV_SUCCESS) {
        std::cout << clr::GREEN << "  ✓ Item soft-deleted.\n" << clr::RESET;
    } else {
        std::cout << clr::RED << "  ✗ " << errorMessage(rc) << "\n" << clr::RESET;
    }
    pressEnterToContinue();
}

/* ─── List All Items ────────────────────────────────────────────────── */

void InventoryManager::listAllItems() {
    std::cout << clr::BOLD << clr::CYAN << "  ── All Active Items ──\n\n" << clr::RESET;

    Item raw[MAX_ITEMS];
    int total = list_all_items(raw, MAX_ITEMS);
    if (total < 0) {
        std::cout << clr::RED << "  ✗ " << errorMessage(total) << "\n" << clr::RESET;
        pressEnterToContinue();
        return;
    }

    /* Filter active items into a vector */
    std::vector<Item> active;
    for (int i = 0; i < total; i++) {
        if (!raw[i].is_deleted) active.push_back(raw[i]);
    }

    if (active.empty()) {
        std::cout << clr::YELLOW << "  No items in inventory.\n" << clr::RESET;
    } else {
        printTableHeader();
        for (const auto& item : active) printTableRow(item);
        printTableFooter(static_cast<int>(active.size()));
    }
    pressEnterToContinue();
}

/* ─── Search by Name ────────────────────────────────────────────────── */

void InventoryManager::searchByName() {
    std::cout << clr::BOLD << clr::CYAN << "  ── Search by Name ──\n" << clr::RESET;
    std::string term = readString("  Search term", MAX_NAME_LEN - 1);

    Item results[MAX_ITEMS];
    int count = search_item_by_name(term.c_str(), results, MAX_ITEMS);
    if (count < 0) {
        std::cout << clr::RED << "  ✗ " << errorMessage(count) << "\n" << clr::RESET;
    } else if (count == 0) {
        std::cout << clr::YELLOW << "  No matching items found.\n" << clr::RESET;
    } else {
        printTableHeader();
        for (int i = 0; i < count; i++) printTableRow(results[i]);
        printTableFooter(count);
    }
    pressEnterToContinue();
}

/* ─── Sort Items ────────────────────────────────────────────────────── */

void InventoryManager::sortItems() {
    std::cout << clr::BOLD << clr::CYAN << "  ── Sort Items ──\n" << clr::RESET;
    std::cout << "  1. Sort by Price (ascending)\n";
    std::cout << "  2. Sort by Price (descending)\n";
    std::cout << "  3. Sort by Quantity (ascending)\n";
    std::cout << "  4. Sort by Quantity (descending)\n";
    int choice = readInt("  Select sort option");

    Item raw[MAX_ITEMS];
    int total = list_all_items(raw, MAX_ITEMS);
    if (total < 0) {
        std::cout << clr::RED << "  ✗ " << errorMessage(total) << "\n" << clr::RESET;
        pressEnterToContinue();
        return;
    }

    std::vector<Item> active;
    for (int i = 0; i < total; i++) {
        if (!raw[i].is_deleted) active.push_back(raw[i]);
    }

    switch (choice) {
        case 1:
            std::sort(active.begin(), active.end(),
                [](const Item& a, const Item& b) { return a.price < b.price; });
            break;
        case 2:
            std::sort(active.begin(), active.end(),
                [](const Item& a, const Item& b) { return a.price > b.price; });
            break;
        case 3:
            std::sort(active.begin(), active.end(),
                [](const Item& a, const Item& b) { return a.quantity < b.quantity; });
            break;
        case 4:
            std::sort(active.begin(), active.end(),
                [](const Item& a, const Item& b) { return a.quantity > b.quantity; });
            break;
        default:
            std::cout << clr::RED << "  Invalid sort option.\n" << clr::RESET;
            pressEnterToContinue();
            return;
    }

    if (active.empty()) {
        std::cout << clr::YELLOW << "  No items to sort.\n" << clr::RESET;
    } else {
        printTableHeader();
        for (const auto& item : active) printTableRow(item);
        printTableFooter(static_cast<int>(active.size()));
    }
    pressEnterToContinue();
}

/* ─── Input helpers ─────────────────────────────────────────────────── */

void InventoryManager::clearInput() const {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

int InventoryManager::readInt(const std::string& prompt) const {
    while (true) {
        std::cout << prompt << ": ";
        std::string line;
        std::getline(std::cin, line);
        try {
            size_t pos;
            int val = std::stoi(line, &pos);
            if (pos == line.size()) return val;
        } catch (...) {}
        std::cout << clr::RED << "  Please enter a valid integer.\n" << clr::RESET;
    }
}

float InventoryManager::readFloat(const std::string& prompt) const {
    while (true) {
        std::cout << prompt << ": ";
        std::string line;
        std::getline(std::cin, line);
        try {
            size_t pos;
            float val = std::stof(line, &pos);
            if (pos == line.size()) return val;
        } catch (...) {}
        std::cout << clr::RED << "  Please enter a valid number.\n" << clr::RESET;
    }
}

std::string InventoryManager::readString(const std::string& prompt, size_t maxLen) const {
    while (true) {
        std::cout << prompt << ": ";
        std::string line;
        std::getline(std::cin, line);
        if (line.empty()) return line; /* allow empty for update flow */
        if (line.size() > maxLen) {
            std::cout << clr::RED << "  Too long (max " << maxLen << " chars).\n" << clr::RESET;
            continue;
        }
        return line;
    }
}

void InventoryManager::pressEnterToContinue() const {
    std::cout << clr::DIM << "\n  Press Enter to continue..." << clr::RESET;
    std::cin.get();
}

/* ─── Error message translation ─────────────────────────────────────── */

std::string InventoryManager::errorMessage(int code) const {
    switch (code) {
        case INV_ERR_FILE:      return "File I/O error. Check disk permissions.";
        case INV_ERR_NOT_FOUND: return "Item not found or has been deleted.";
        case INV_ERR_DUPLICATE: return "An item with that ID already exists.";
        case INV_ERR_INVALID:   return "Invalid input parameters.";
        case INV_ERR_FULL:      return "Inventory is full.";
        default:                return "Unknown error (code " + std::to_string(code) + ").";
    }
}
