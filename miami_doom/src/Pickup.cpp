#include "Pickup.h"
#include "Player.h"
#include "Audio.h"

#include <cmath>
#include <algorithm>

void Pickup::init(PickupType t, Vec2d p) {
    type      = t;
    pos       = p;
    collected = false;
    bobPhase  = 0.0;
}

void Pickup::update(double dt) {
    if (!collected) bobPhase += dt * 2.2;
}

bool Pickup::tryCollect(Player& player, Audio& audio) {
    if (collected) return false;

    double dx = player.posX - pos.x;
    double dy = player.posY - pos.y;
    if (dx*dx + dy*dy > 0.6*0.6) return false;

    collected = true;
    audio.playSound("item_pickup", 0.9f);

    switch (type) {
        case PickupType::HEALTH_VIAL:
            player.heal(10);
            break;
        case PickupType::MEDKIT:
            player.heal(25);
            break;
        case PickupType::ARMOR_VEST:
            player.addArmor(50);
            break;
        case PickupType::ARMOR_SUIT:
            player.addArmor(100);
            break;
        case PickupType::MEGA_HEALTH:
            player.health = std::min(player.health + 100, 200);
            player.maxHealth = std::max(player.maxHealth, 200);
            break;
        case PickupType::AMMO_PISTOL:
            player.ammo[2] = std::min(player.ammo[2] + 20, player.maxAmmo[2]);
            player.ammo[3] = std::min(player.ammo[3] + 14, player.maxAmmo[3]);
            break;
        case PickupType::AMMO_UZI:
            player.ammo[4] = std::min(player.ammo[4] + 50, player.maxAmmo[4]);
            break;
        case PickupType::AMMO_SHOTGUN:
            player.ammo[5] = std::min(player.ammo[5] + 10, player.maxAmmo[5]);
            break;
        case PickupType::INVISIBILITY:
            player.invisibilityTimer = 30.0;
            break;
        case PickupType::RAD_SUIT:
            player.radSuitTimer = 60.0;
            break;
        case PickupType::BACKPACK:
            if (!player.backpackCollected) {
                player.backpackCollected = true;
                for (int i = 1; i <= 5; ++i) player.maxAmmo[i] *= 2;
            }
            break;
        case PickupType::KEY_BLUE:
            player.hasKeyBlue = true;
            audio.playSound("key_pickup", 1.0f);
            break;
        case PickupType::KEY_RED:
            player.hasKeyRed = true;
            audio.playSound("key_pickup", 1.0f);
            break;
        case PickupType::KEY_YELLOW:
            player.hasKeyYellow = true;
            audio.playSound("key_pickup", 1.0f);
            break;
        case PickupType::EXIT_TRIGGER:
            // Handled by Game
            break;
    }
    return true;
}

const char* Pickup::spriteKey() const {
    switch (type) {
        case PickupType::HEALTH_VIAL:   return "pickup_health_vial";
        case PickupType::MEDKIT:        return "pickup_medkit";
        case PickupType::ARMOR_VEST:    return "pickup_armor_vest";
        case PickupType::ARMOR_SUIT:    return "pickup_armor_suit";
        case PickupType::AMMO_PISTOL:   return "pickup_ammo_pistol";
        case PickupType::AMMO_UZI:      return "pickup_ammo_uzi";
        case PickupType::AMMO_SHOTGUN:  return "pickup_ammo_shotgun";
        case PickupType::MEGA_HEALTH:   return "pickup_mega_health";
        case PickupType::INVISIBILITY:  return "pickup_invisibility";
        case PickupType::RAD_SUIT:      return "pickup_rad_suit";
        case PickupType::BACKPACK:      return "pickup_backpack";
        case PickupType::KEY_BLUE:      return "pickup_key_blue";
        case PickupType::KEY_RED:       return "pickup_key_red";
        case PickupType::KEY_YELLOW:    return "pickup_key_yellow";
        default:                        return "pickup_health_vial";
    }
}
