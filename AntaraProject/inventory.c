/*
 * inventory.c - C Data Layer Implementation
 * Persistent inventory storage using fixed-size binary records.
 */

#include "inventory.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>

/* Create file if it doesn't exist */
static int ensure_file_exists(void) {
    FILE* fp = fopen(INVENTORY_FILE, "ab");
    if (!fp) return INV_ERR_FILE;
    fclose(fp);
    return INV_SUCCESS;
}

/* Locate a record by ID, return byte offset */
static int find_record_position(int id, Item* item_out, long* pos_out) {
    FILE* fp = fopen(INVENTORY_FILE, "rb");
    if (!fp) return INV_ERR_FILE;
    Item temp;
    long position = 0;
    while (fread(&temp, sizeof(Item), 1, fp) == 1) {
        if (temp.id == id) {
            if (item_out) *item_out = temp;
            if (pos_out)  *pos_out  = position;
            fclose(fp);
            return INV_SUCCESS;
        }
        position += (long)sizeof(Item);
    }
    fclose(fp);
    return INV_ERR_NOT_FOUND;
}

int add_item(Item item) {
    if (item.id <= 0 || item.quantity < 0 || item.price < 0.0f || strlen(item.name) == 0)
        return INV_ERR_INVALID;
    if (ensure_file_exists() != INV_SUCCESS) return INV_ERR_FILE;

    Item existing;
    if (find_record_position(item.id, &existing, NULL) == INV_SUCCESS)
        return INV_ERR_DUPLICATE;

    item.is_deleted = 0;
    FILE* fp = fopen(INVENTORY_FILE, "ab");
    if (!fp) return INV_ERR_FILE;
    size_t written = fwrite(&item, sizeof(Item), 1, fp);
    fclose(fp);
    return (written == 1) ? INV_SUCCESS : INV_ERR_FILE;
}

int get_item_by_id(int id, Item* result) {
    if (!result || id <= 0) return INV_ERR_INVALID;
    if (ensure_file_exists() != INV_SUCCESS) return INV_ERR_FILE;

    Item found;
    int rc = find_record_position(id, &found, NULL);
    if (rc != INV_SUCCESS) return rc;
    if (found.is_deleted) return INV_ERR_NOT_FOUND;
    *result = found;
    return INV_SUCCESS;
}

int update_item(int id, Item updated_item) {
    if (id <= 0) return INV_ERR_INVALID;
    if (ensure_file_exists() != INV_SUCCESS) return INV_ERR_FILE;

    Item existing;
    long position;
    int rc = find_record_position(id, &existing, &position);
    if (rc != INV_SUCCESS) return rc;
    if (existing.is_deleted) return INV_ERR_NOT_FOUND;

    updated_item.id = id;
    updated_item.is_deleted = 0;

    FILE* fp = fopen(INVENTORY_FILE, "r+b");
    if (!fp) return INV_ERR_FILE;
    if (fseek(fp, position, SEEK_SET) != 0) { fclose(fp); return INV_ERR_FILE; }
    size_t written = fwrite(&updated_item, sizeof(Item), 1, fp);
    fclose(fp);
    return (written == 1) ? INV_SUCCESS : INV_ERR_FILE;
}

int delete_item(int id) {
    if (id <= 0) return INV_ERR_INVALID;
    if (ensure_file_exists() != INV_SUCCESS) return INV_ERR_FILE;

    Item existing;
    long position;
    int rc = find_record_position(id, &existing, &position);
    if (rc != INV_SUCCESS) return rc;
    if (existing.is_deleted) return INV_ERR_NOT_FOUND;

    existing.is_deleted = 1;

    FILE* fp = fopen(INVENTORY_FILE, "r+b");
    if (!fp) return INV_ERR_FILE;
    if (fseek(fp, position, SEEK_SET) != 0) { fclose(fp); return INV_ERR_FILE; }
    size_t written = fwrite(&existing, sizeof(Item), 1, fp);
    fclose(fp);
    return (written == 1) ? INV_SUCCESS : INV_ERR_FILE;
}

int list_all_items(Item items[], int max_items) {
    if (!items || max_items <= 0) return INV_ERR_INVALID;
    if (ensure_file_exists() != INV_SUCCESS) return INV_ERR_FILE;

    FILE* fp = fopen(INVENTORY_FILE, "rb");
    if (!fp) return INV_ERR_FILE;

    int count = 0;
    Item temp;
    while (count < max_items && fread(&temp, sizeof(Item), 1, fp) == 1) {
        items[count++] = temp;
    }
    if (ferror(fp)) { fclose(fp); return INV_ERR_FILE; }
    fclose(fp);
    return count;
}

int get_next_id(void) {
    if (ensure_file_exists() != INV_SUCCESS) return INV_ERR_FILE;
    FILE* fp = fopen(INVENTORY_FILE, "rb");
    if (!fp) return INV_ERR_FILE;

    int max_id = 0;
    Item temp;
    while (fread(&temp, sizeof(Item), 1, fp) == 1) {
        if (temp.id > max_id) max_id = temp.id;
    }
    fclose(fp);
    return max_id + 1;
}

int search_item_by_name(const char* search_term, Item results[], int max_results) {
    if (!search_term || !results || max_results <= 0) return INV_ERR_INVALID;
    if (ensure_file_exists() != INV_SUCCESS) return INV_ERR_FILE;

    FILE* fp = fopen(INVENTORY_FILE, "rb");
    if (!fp) return INV_ERR_FILE;

    int count = 0;
    Item temp;
    char lower_term[MAX_NAME_LEN];
    int i;
    for (i = 0; search_term[i] && i < MAX_NAME_LEN - 1; i++)
        lower_term[i] = (char)tolower((unsigned char)search_term[i]);
    lower_term[i] = '\0';

    while (count < max_results && fread(&temp, sizeof(Item), 1, fp) == 1) {
        if (temp.is_deleted) continue;
        char lower_name[MAX_NAME_LEN];
        int j;
        for (j = 0; temp.name[j] && j < MAX_NAME_LEN - 1; j++)
            lower_name[j] = (char)tolower((unsigned char)temp.name[j]);
        lower_name[j] = '\0';
        if (strstr(lower_name, lower_term) != NULL)
            results[count++] = temp;
    }
    fclose(fp);
    return count;
}
