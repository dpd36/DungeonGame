#ifndef HEALTHPOTION_H
#define HEALTHPOTION_H

#include "Game/Systems/Item/Item.h"


class HealthPotion : public Item {
    public:
        HealthPotion(float xPos, float yPos);
        void Render(SDL_Renderer* renderer) const override;
        bool Apply(Player& player) override;  // Returns true if item was consumed

    private:
        // Could add fields like heal amount, etc. For now it's just a placeholder.
};

#endif // HEALTHPOTION_H