#ifndef __AI_DATA__
#define __AI_DATA__

#include <vector>

struct AIDataInput
{
    std::vector<float> obs;
    float shoot_reward = 0.0f;
    float move_reward = 0.0f;
    bool done = false;
    int score = 0;
    int ticks = 0;
};

typedef struct AIDataOutput
{
    bool up = false;
    bool down = false;
    bool right = false;
    bool left = false;

    bool shoot = false;
    float x = 0;
    float y = 0;
} AIDataOutput;

#endif