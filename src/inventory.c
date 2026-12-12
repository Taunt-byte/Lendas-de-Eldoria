#include "inventory.h"

#include <stdlib.h>
#include <string.h>

void inventory_clear(Inventory *inv)
{
    memset(inv, 0, sizeof *inv);
}

static int stack_limit(ItemId item)
{
    int max = item_def(item)->max_stack;
    return max > 0 ? max : 1;
}

int inventory_add(Inventory *inv, ItemId item, int quantity)
{
    if (item == ITEM_NONE || quantity <= 0) {
        return 0;
    }
    int limit = stack_limit(item);

    /* 1) completa pilhas existentes */
    for (int i = 0; i < INVENTORY_SIZE && quantity > 0; i++) {
        ItemStack *s = &inv->slots[i];
        if (s->item == item && s->quantity < limit) {
            int space = limit - s->quantity;
            int moved = quantity < space ? quantity : space;
            s->quantity += moved;
            quantity -= moved;
        }
    }
    /* 2) ocupa slots vazios */
    for (int i = 0; i < INVENTORY_SIZE && quantity > 0; i++) {
        ItemStack *s = &inv->slots[i];
        if (s->item == ITEM_NONE) {
            int moved = quantity < limit ? quantity : limit;
            s->item = item;
            s->quantity = moved;
            quantity -= moved;
        }
    }
    return quantity;
}

bool inventory_can_add(const Inventory *inv, ItemId item, int quantity)
{
    int limit = stack_limit(item);
    int space = 0;
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        const ItemStack *s = &inv->slots[i];
        if (s->item == ITEM_NONE) {
            space += limit;
        } else if (s->item == item) {
            space += limit - s->quantity;
        }
        if (space >= quantity) {
            return true;
        }
    }
    return false;
}

bool inventory_remove(Inventory *inv, ItemId item, int quantity)
{
    if (inventory_count(inv, item) < quantity) {
        return false;
    }
    for (int i = INVENTORY_SIZE - 1; i >= 0 && quantity > 0; i--) {
        ItemStack *s = &inv->slots[i];
        if (s->item == item) {
            int taken = quantity < s->quantity ? quantity : s->quantity;
            s->quantity -= taken;
            quantity -= taken;
            if (s->quantity <= 0) {
                s->item = ITEM_NONE;
                s->quantity = 0;
            }
        }
    }
    return true;
}

void inventory_remove_at(Inventory *inv, int slot, int quantity)
{
    if (slot < 0 || slot >= INVENTORY_SIZE) return;
    ItemStack *s = &inv->slots[slot];
    s->quantity -= quantity;
    if (s->quantity <= 0) {
        s->item = ITEM_NONE;
        s->quantity = 0;
    }
}

int inventory_count(const Inventory *inv, ItemId item)
{
    int total = 0;
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (inv->slots[i].item == item) {
            total += inv->slots[i].quantity;
        }
    }
    return total;
}

int inventory_used_slots(const Inventory *inv)
{
    int used = 0;
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (inv->slots[i].item != ITEM_NONE) used++;
    }
    return used;
}

static int compare_stacks(const void *a, const void *b)
{
    const ItemStack *sa = a, *sb = b;
    if (sa->item == ITEM_NONE) return sb->item == ITEM_NONE ? 0 : 1;
    if (sb->item == ITEM_NONE) return -1;
    int ta = (int)item_def(sa->item)->type, tb = (int)item_def(sb->item)->type;
    if (ta != tb) return ta - tb;
    return (int)sa->item - (int)sb->item;
}

void inventory_sort(Inventory *inv)
{
    Inventory copy = *inv;
    inventory_clear(inv);
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (copy.slots[i].item != ITEM_NONE) {
            inventory_add(inv, copy.slots[i].item, copy.slots[i].quantity);
        }
    }
    qsort(inv->slots, INVENTORY_SIZE, sizeof(ItemStack), compare_stacks);
}
