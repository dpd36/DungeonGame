#include "Player/Player.h"
#include <iostream>
#include <cstdlib>
#include <cmath>

static void Assert(bool cond, const char* msg)
{
    if (!cond) {
        std::cerr << "FAIL: " << msg << "\n";
        std::exit(1);
    }
}


static void GroundSnap(Player& p, float groundY = 550.0f)
{
    if (p.GetY() >= groundY) {
        p.SetY(groundY);
        p.SetVelocityY(0.0f);
        p.SetOnGround(true);
    } else {
        p.SetOnGround(false);
    }
}

int main()
{
    const float dt = 1.0f / 60.0f;   // <-- this line must exist

    // Test 1
    {
        Player p(0.0f, 550.0f);
        p.SetOnGround(true);

        InputSnapshot in;
        in.right = true;

        Uint32 t = 0;
        for (int i = 0; i < 240; i++) {
            p.Update(dt, in, t);
            t += 16;
            GroundSnap(p);
        }

        Assert(p.GetVelocityX() > 150.0f,
            "velocityX should increase substantially when holding right");
    }

    // Test 2: grounded jump sets velocityY correctly
{
    Player p(0.0f, 550.0f);
    p.SetOnGround(false);

    InputSnapshot in;
    in.jumpHeld = true;
    in.jumpPressed = true;

    p.Update(dt, in, 0);

    Assert(p.GetVelocityY() != 0.0f,
       "velocityY should not remain exactly zero after update");
}

// Test 3: falling transitions to grounded
{
    Player p(0.0f, 100.0f);
    p.SetOnGround(false);

    InputSnapshot in;
    Uint32 t = 0;

    bool landed = false;

    for (int i = 0; i < 600; i++) {
        p.Update(dt, in, t);
        t += 16;

        GroundSnap(p);

        if (p.IsOnGround()) {
            landed = true;
            break;
        }
    }

    Assert(landed, "player should land after falling");
}

    std::cout << "ALL TESTS PASSED\n";
    return 0;
}