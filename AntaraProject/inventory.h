/*
 * inventory.h - C Data Layer Header
 * 
 * Defines the Item struct and function prototypes for binary file-based
 * inventory storage. All data persistence is handled through this C module,
 * providing a clean separation between the data layer (C) and the UI/logic
 * layer (C++).
 * 
 * Storage format: Fixed-size binary records in "inventory.dat"
 * Deletion strategy: Soft delete via is_deleted flag
 */

#ifndef INVENTORY_H
#define INVENTORY_H

#ifdef __cplusplus
extern "C" {
#endif

/* ─── Constants ─────────────────────────────────────────────────────── */

#define INVENTORY_FILE   "inventory.dat"
#define MAX_NAME_LEN     40
#define MAX_ITEMS        1000

/* ─── Data Structure ────────────────────────────────────────────────── */

typedef struct {
    int   id;                    /* Unique item identifier              */
    char  name[MAX_NAME_LEN];    /* Item name (null-terminated string)  */
    int   quantity;              /* Stock quantity (>= 0)               */
    float price;                 /* Unit price (>= 0.0)                 */
    int   is_deleted;            /* Soft-delete flag: 0=active, 1=del   */
} Item;

/* ─── Return Codes ──────────────────────────────────────────────────── */

#define INV_SUCCESS           0
#define INV_ERR_FILE         -1   /* File open/read/write failure       */
#define INV_ERR_NOT_FOUND    -2   /* Item with given ID not found       */
#define INV_ERR_DUPLICATE    -3   /* Item with given ID already exists  */
#define INV_ERR_INVALID      -4   /* Invalid input parameters           */
#define INV_ERR_FULL         -5   /* Maximum item capacity reached      */

/* ─── Function Prototypes ───────────────────────────────────────────── */

/*
 * add_item - Append a new item record to the inventory file.
 * @item: The Item struct to store (id must be unique among active records).
 * Returns: INV_SUCCESS on success, or a negative error code.
 */
int add_item(Item item);

/*
 * get_item_by_id - Retrieve an active item by its ID.
 * @id:     The item ID to search for.
 * @result: Pointer to an Item struct to populate with the found record.
 * Returns: INV_SUCCESS on success, or a negative error code.
 *          Only returns active (non-deleted) items.
 */
int get_item_by_id(int id, Item* result);

/*
 * update_item - Overwrite an existing active item record.
 * @id:           The ID of the item to update.
 * @updated_item: The new Item data to write (id field is preserved).
 * Returns: INV_SUCCESS on success, or a negative error code.
 */
int update_item(int id, Item updated_item);

/*
 * delete_item - Soft-delete an item by setting is_deleted = 1.
 * @id: The ID of the item to mark as deleted.
 * Returns: INV_SUCCESS on success, or a negative error code.
 */
int delete_item(int id);

/*
 * list_all_items - Load all records (including deleted) into an array.
 * @items:     Pre-allocated array to receive Item records.
 * @max_items: Maximum number of items the array can hold.
 * Returns: The number of items loaded (>= 0), or a negative error code.
 *          Caller is responsible for filtering by is_deleted if needed.
 */
int list_all_items(Item items[], int max_items);

/*
 * get_next_id - Determine the next available auto-increment ID.
 * Scans all records (including deleted) and returns max(id) + 1.
 * Returns: The next ID (>= 1), or a negative error code on file failure.
 */
int get_next_id(void);

/*
 * search_item_by_name - Find items whose name contains the search term.
 * @search_term: Substring to search for (case-insensitive).
 * @results:     Pre-allocated array to receive matching Item records.
 * @max_results: Maximum number of results the array can hold.
 * Returns: The number of matching active items found (>= 0), or negative error.
 */
int search_item_by_name(const char* search_term, Item results[], int max_results);

#ifdef __cplusplus
}
#endif

#endif /* INVENTORY_H */
