#ifndef __GAME__
#define __GAME__

#include <list>
#include <string>
#include <SDL2/SDL.h>
#include "defines.hpp"
#include "Game/GameStatut.hpp"
#include "UI/UIManager.hpp"
#include "Projectile/ProjectileManager.hpp"
#include "Player/PlayerManager.hpp"
#include "Enemy/EnemyManager.hpp"

#if PYTHON
#include "Game/AIData.hpp"
#endif

class Game
{
private:
    int score = 0;
    int last_score = 0;
    int width = 1000;
    int height = 1000;
    bool run = true;
    SDL_Renderer *renderer = NULL;
    SDL_Window *window = NULL;
    GameStatut statut = START;

    SDL_Rect rect_background = {0, 0, 0, 0};
    SDL_Texture *play_background = NULL;

    UIManager ui_manager;
    ProjectileManager projectile_manager;
    PlayerManager player_manager;
    EnemyManager enemy_manager;

#if PYTHON
    int ticks = 0;
    float shoot_reward = 0.f;
    float move_reward = 0.f;
    bool show_ia_play = false;
    void HandleAIOutput(AIDataOutput _ai_data_output);
    AIDataInput GetAIInput();
    std::vector<unsigned char> GetAIInputCNN();
#endif

    void InitWindow();
    void HandleEvent(SDL_Event _event);
    void Update();
    void Display();
    void CheckCollision();

public:
    Game();
    ~Game();

    void Run();
    bool IsRunning() { return run; }

#if PYTHON
    void ShowAIPlay(bool _show);
    AIDataInput Reset();
    AIDataInput Step(AIDataOutput _ia_data_outpu);
    std::vector<unsigned char> CNNStep(AIDataOutput _ia_data_outpu);
#endif
};

#endif