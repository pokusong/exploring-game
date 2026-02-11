#pragma once

#include <string>
#include <array>

// Item types that can be collected and used
enum class ItemType {
    NONE,
    SWORD,       // Increases attack damage
    SHIELD,      // Blocks some damage
    POTION,      // Legacy (treated as green)
    POTION_GREEN,// Heal + slow 3s
    POTION_RED,  // +damage 10s, +25% damage taken 10s
    POTION_BLUE  // Extra mid-air jump 15s
};

// Individual item in inventory
struct Item {
    ItemType type;
    int quantity;
    // Potion sub-counts: all potions stack in one slot (green + red + blue)
    int potionGreen;
    int potionRed;
    int potionBlue;
    
    Item() : type(ItemType::NONE), quantity(0), potionGreen(0), potionRed(0), potionBlue(0) {}
    Item(ItemType t, int q = 1) : type(t), quantity(q), potionGreen(0), potionRed(0), potionBlue(0) {}
    
    bool isEmpty() const { return type == ItemType::NONE || quantity <= 0; }
    bool isPotionSlot() const {
        return type == ItemType::POTION || type == ItemType::POTION_GREEN ||
               type == ItemType::POTION_RED || type == ItemType::POTION_BLUE;
    }
};

// Inventory with hotbar slots
class Inventory {
public:
    static constexpr int HOTBAR_SIZE = 5;
    
    Inventory();
    ~Inventory() = default;
    
    // Add item to inventory (returns true if successful)
    bool addItem(ItemType type, int quantity = 1);
    
    // Remove item from slot (returns true if item existed)
    bool removeItem(int slot, int quantity = 1);
    
    // Use item in slot (consume potions, equip weapons/shields)
    bool useItem(int slot);
    
    // Get item at slot
    const Item& getItem(int slot) const;
    
    // Get currently selected slot
    int getSelectedSlot() const { return m_selectedSlot; }
    void setSelectedSlot(int slot);
    
    // Get currently equipped items
    bool hasSwordEquipped() const { return m_swordEquipped; }
    bool hasShieldEquipped() const { return m_shieldEquipped; }
    
    // Directly equip items (used when picking up)
    void equipSword() { m_swordEquipped = true; m_swordDurability = m_maxSwordDurability; }
    void equipShield() { m_shieldEquipped = true; }
    void unequipSword() { m_swordEquipped = false; }
    void unequipShield() { m_shieldEquipped = false; }
    
    // Get bonuses from equipped items
    float getAttackMultiplier() const { return m_swordEquipped ? 2.0f : 1.0f; }
    float getDamageReduction() const { return m_shieldEquipped ? 0.5f : 0.0f; }
    
    // Sword durability
    int getSwordDurability() const { return m_swordDurability; }
    int getMaxSwordDurability() const { return m_maxSwordDurability; }
    void useSwordHit();  // Called when sword hits something, reduces durability

private:
    ItemType m_lastUsedPotionType;  // Set by usePotion(slot) for Player buffs

public:
    // Check if player has any potion
    bool hasPotion() const;
    
    // Use potion in slot (returns health to restore; 0 if no potion. Call getLastUsedPotionType() after for buffs.)
    int usePotion(int slot);
    ItemType getLastUsedPotionType() const { return m_lastUsedPotionType; }
    
    // Legacy: use first potion found
    int usePotion();
    
    // Reset inventory
    void reset();
    
    // Potion stack limit (shop upgrade increases this)
    int getMaxPotionStack() const { return m_maxPotionStack; }
    void setMaxPotionStack(int maxStack);
    
    // Get item name for display
    static std::string getItemName(ItemType type);
    
private:
    std::array<Item, HOTBAR_SIZE> m_hotbar;
    int m_selectedSlot;
    
    // Equipped items (separate from hotbar)
    bool m_swordEquipped;
    bool m_shieldEquipped;
    
    // Sword durability
    int m_swordDurability;
    static constexpr int m_maxSwordDurability = 10;
    
    // Max potions per stack (shop upgrade)
    int m_maxPotionStack;
};
