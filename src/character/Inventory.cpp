#include "character/Inventory.h"
#include <iostream>

Inventory::Inventory()
    : m_selectedSlot(0)
    , m_swordEquipped(false)
    , m_shieldEquipped(false)
    , m_swordDurability(0)
    , m_lastUsedPotionType(ItemType::NONE)
    , m_maxPotionStack(1000)
{
    reset();
}

bool Inventory::addItem(ItemType type, int quantity) {
    if (type == ItemType::NONE) return false;
    
    bool isPotion = (type == ItemType::POTION || type == ItemType::POTION_GREEN ||
                     type == ItemType::POTION_RED || type == ItemType::POTION_BLUE);
    
    if (isPotion) {
        // Stack ALL potions in one slot: find any slot that has potions and room
        for (int i = 0; i < HOTBAR_SIZE; i++) {
            if (m_hotbar[i].isPotionSlot() && m_hotbar[i].quantity < m_maxPotionStack) {
                int add = std::min(quantity, m_maxPotionStack - m_hotbar[i].quantity);
                if (add <= 0) break;
                m_hotbar[i].quantity += add;
                if (type == ItemType::POTION || type == ItemType::POTION_GREEN) m_hotbar[i].potionGreen += add;
                else if (type == ItemType::POTION_RED) m_hotbar[i].potionRed += add;
                else if (type == ItemType::POTION_BLUE) m_hotbar[i].potionBlue += add;
                return true;
            }
        }
        // No stackable slot: find empty slot
        for (int i = 0; i < HOTBAR_SIZE; i++) {
            if (m_hotbar[i].isEmpty()) {
                int q = std::min(quantity, m_maxPotionStack);
                m_hotbar[i].type = type;
                m_hotbar[i].quantity = q;
                m_hotbar[i].potionGreen = (type == ItemType::POTION || type == ItemType::POTION_GREEN) ? q : 0;
                m_hotbar[i].potionRed = (type == ItemType::POTION_RED) ? q : 0;
                m_hotbar[i].potionBlue = (type == ItemType::POTION_BLUE) ? q : 0;
                return true;
            }
        }
        return false;
    }
    
    // Non-potion: stack with same type only
    for (int i = 0; i < HOTBAR_SIZE; i++) {
        if (m_hotbar[i].type == type) {
            m_hotbar[i].quantity += quantity;
            return true;
        }
    }
    for (int i = 0; i < HOTBAR_SIZE; i++) {
        if (m_hotbar[i].isEmpty()) {
            m_hotbar[i] = Item(type, quantity);
            return true;
        }
    }
    return false;
}

bool Inventory::removeItem(int slot, int quantity) {
    if (slot < 0 || slot >= HOTBAR_SIZE) return false;
    if (m_hotbar[slot].isEmpty()) return false;
    
    m_hotbar[slot].quantity -= quantity;
    if (m_hotbar[slot].quantity <= 0) {
        m_hotbar[slot] = Item();
    }
    return true;
}

bool Inventory::useItem(int slot) {
    if (slot < 0 || slot >= HOTBAR_SIZE) return false;
    if (m_hotbar[slot].isEmpty()) return false;
    
    ItemType type = m_hotbar[slot].type;
    
    switch (type) {
        case ItemType::SWORD:
            m_swordEquipped = !m_swordEquipped;
            return true;
            
        case ItemType::SHIELD:
            m_shieldEquipped = !m_shieldEquipped;
            return true;
            
        case ItemType::POTION:
        case ItemType::POTION_GREEN:
        case ItemType::POTION_RED:
        case ItemType::POTION_BLUE:
            // Potion is consumed when used, handled in Player::useItemInSlot via usePotion(slot)
            return true;
            
        default:
            return false;
    }
}

const Item& Inventory::getItem(int slot) const {
    static Item emptyItem;
    if (slot < 0 || slot >= HOTBAR_SIZE) return emptyItem;
    return m_hotbar[slot];
}

void Inventory::setSelectedSlot(int slot) {
    if (slot >= 0 && slot < HOTBAR_SIZE) {
        m_selectedSlot = slot;
    }
}

bool Inventory::hasPotion() const {
    for (int i = 0; i < HOTBAR_SIZE; i++) {
        ItemType t = m_hotbar[i].type;
        if ((t == ItemType::POTION || t == ItemType::POTION_GREEN || t == ItemType::POTION_RED || t == ItemType::POTION_BLUE) && m_hotbar[i].quantity > 0) {
            return true;
        }
    }
    return false;
}

int Inventory::usePotion(int slot) {
    if (slot < 0 || slot >= HOTBAR_SIZE) return 0;
    Item& it = m_hotbar[slot];
    if (!it.isPotionSlot() || it.quantity <= 0) {
        m_lastUsedPotionType = ItemType::NONE;
        return 0;
    }
    // Consume one potion: prefer green (heal), then red, then blue
    ItemType consumed = ItemType::NONE;
    if (it.potionGreen > 0) {
        it.potionGreen--;
        consumed = ItemType::POTION_GREEN;
    } else if (it.potionRed > 0) {
        it.potionRed--;
        consumed = ItemType::POTION_RED;
    } else if (it.potionBlue > 0) {
        it.potionBlue--;
        consumed = ItemType::POTION_BLUE;
    }
    it.quantity--;
    if (it.quantity <= 0) {
        it = Item();
        // Compact: move next potion stack from a higher slot into this gap so potions stay left-aligned
        for (int j = slot + 1; j < HOTBAR_SIZE; j++) {
            if (m_hotbar[j].isPotionSlot() && m_hotbar[j].quantity > 0) {
                m_hotbar[slot] = m_hotbar[j];
                m_hotbar[j] = Item();
                break;
            }
        }
    } else {
        // Update display type to first remaining potion type
        if (it.potionGreen > 0) it.type = ItemType::POTION_GREEN;
        else if (it.potionRed > 0) it.type = ItemType::POTION_RED;
        else if (it.potionBlue > 0) it.type = ItemType::POTION_BLUE;
    }
    m_lastUsedPotionType = consumed;
    if (consumed == ItemType::POTION || consumed == ItemType::POTION_GREEN) return 40;
    return 0;
}

int Inventory::usePotion() {
    for (int i = 0; i < HOTBAR_SIZE; i++) {
        ItemType t = m_hotbar[i].type;
        if ((t == ItemType::POTION || t == ItemType::POTION_GREEN || t == ItemType::POTION_RED || t == ItemType::POTION_BLUE) && m_hotbar[i].quantity > 0) {
            return usePotion(i);
        }
    }
    return 0;
}

void Inventory::reset() {
    for (int i = 0; i < HOTBAR_SIZE; i++) {
        m_hotbar[i] = Item();
    }
    m_selectedSlot = 0;
    m_swordEquipped = false;
    m_shieldEquipped = false;
    m_swordDurability = 0;
}

void Inventory::setMaxPotionStack(int maxStack) {
    m_maxPotionStack = std::max(1, std::min(9999, maxStack));
}

void Inventory::useSwordHit() {
    if (m_swordEquipped && m_swordDurability > 0) {
        m_swordDurability--;
        if (m_swordDurability <= 0) {
            // Sword broke!
            m_swordEquipped = false;
            // Remove sword from inventory
            for (int i = 0; i < HOTBAR_SIZE; i++) {
                if (m_hotbar[i].type == ItemType::SWORD) {
                    m_hotbar[i].quantity--;
                    if (m_hotbar[i].quantity <= 0) {
                        m_hotbar[i] = Item();
                    }
                    break;
                }
            }
        }
    }
}

std::string Inventory::getItemName(ItemType type) {
    switch (type) {
        case ItemType::SWORD: return "Sword";
        case ItemType::SHIELD: return "Shield";
        case ItemType::POTION:
        case ItemType::POTION_GREEN: return "Green Potion";
        case ItemType::POTION_RED: return "Red Potion";
        case ItemType::POTION_BLUE: return "Blue Potion";
        default: return "Empty";
    }
}
