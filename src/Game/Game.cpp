#include <iostream>
#include <list>
#include <string>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_image.h>
#include "defines.hpp"
#include "Game/GameStatut.hpp"
#include "UI/UIManager.hpp"
#include "Projectile/ProjectileManager.hpp"
#include "Player/PlayerManager.hpp"
#include "Enemy/EnemyManager.hpp"
#include "Game/Game.hpp"
#include "Enemy/Asteroid/Asteroid.hpp"

#if PYTHON
#include "Game/AIData.hpp"
#endif

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

Game::Game()
{
    if (SDL_Init(SDL_INIT_VIDEO) != 0)
    {
        SDL_Log("Erreur: initialisation de SDL : %s\n", SDL_GetError());
    }

    int imgFlags = IMG_INIT_WEBP;
    if (!(IMG_Init(imgFlags) & imgFlags))
    {
        SDL_Log("Erreur: initialisation de SDL_image : %s\n", IMG_GetError());
    }

    if (TTF_Init() != 0)
    {
        SDL_Log("Erreur: initialisation de SDL_TTF : %s\n", SDL_GetError());
    }

    InitWindow();
}

void Game::InitWindow()
{
    // Creation de la fenetre.

#if PYTHON
    SDL_WindowFlags window_flags = SDL_WINDOW_HIDDEN;
#else
    SDL_WindowFlags window_flags = SDL_WINDOW_FULLSCREEN_DESKTOP;
#endif

    window = SDL_CreateWindow("Space Shooter", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 900, 900, window_flags);

    // Creation du rendu.

#if PYTHON
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE | SDL_RENDERER_PRESENTVSYNC);
#else
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
#endif

    if (SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND) != 0)
    {
        SDL_Log("Erreur: initialisation de SDL_TTF : %s\n", SDL_GetError());
    }

    // Icon de la fenetre.
    SDL_Surface *icon = IMG_Load(PLAYER_ACTIVE_1_TEXTURE_PATH.data());
    SDL_SetWindowIcon(window, icon);

    SDL_GetWindowSize(window, &width, &height);

    if (width < height)
    {
        int tmp = width;
        width = height;
        height = tmp;
    }

    rect_background = {0, 0, width, height};

    play_background = Utils::CreateTexture(renderer, PLAY_BACKGROUND_TEXTURE_PATH, rect_background);

    SDL_Point spawn = {int(width / 2.f), int(height / 2.f)};
    player_manager.Init(PLAYER_BASE_HP, spawn, renderer);
    ui_manager.Init(renderer, width, height, &score, &last_score, player_manager.GetPlayerHpPtr());
    enemy_manager.Init(renderer);
    projectile_manager.Init(renderer);
}

Game::~Game()
{
    player_manager.Clean();
    enemy_manager.Clean();
    projectile_manager.Clean();

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);

    TTF_Quit();
    SDL_Quit();
}

void Game::HandleEvent(SDL_Event _event)
{
#if !PYTHON
    while (SDL_PollEvent(&_event))
    {
        switch (statut)
        {
        case START:
        {
            statut = ui_manager.HandleEvent(_event, statut);
        }
        break;

        case PLAY:
        {
            statut = ui_manager.HandleEvent(_event, statut);
            player_manager.HandleEvent(_event, statut);
            projectile_manager.HandleEvent(_event, *(player_manager.GetPlayerPositionPtr()), statut);
        }
        break;

        case PAUSE:
        {
            statut = ui_manager.HandleEvent(_event, statut);
        }
        break;

        case GAME_OVER:
        {
            statut = ui_manager.HandleEvent(_event, statut);
        }
        break;

        case STOP:
        {
        }
        break;
        default:
            break;
        }
    }
#else
    while (SDL_PollEvent(&_event))
    {
        if (_event.type == SDL_QUIT)
        {
            statut = GAME_OVER;
        }
    }
#endif
}

#if !PYTHON
void Game::Update()
{
    ui_manager.Update(statut);
    player_manager.Update(width, height);
    enemy_manager.Update(width, height);
    projectile_manager.Update(width, height);
}
#endif

void Game::Display()
{
    ui_manager.Display(renderer, statut);
    player_manager.Display(renderer);
    enemy_manager.Display(renderer);
    projectile_manager.Display(renderer);
}

void Game::CheckCollision()
{
    auto *list_projectiles = projectile_manager.GetPlayerProjectilePtr();
    auto *list_asteroids = enemy_manager.GetAsteroidListPtr();

    for (auto p = list_projectiles->begin(); p != list_projectiles->end();)
    {
        bool projectile_detruit = false;

        for (auto a = list_asteroids->begin(); a != list_asteroids->end();)
        {
            SDL_Rect asteroid_rect = {a->GetPosition()->x - 25 * a->GetSize(), a->GetPosition()->y - 25 * a->GetSize(), 50 * a->GetSize(), 50 * a->GetSize()};

            if (SDL_PointInRect(p->GetPosition(), &asteroid_rect))
            {

                if (enemy_manager.AddAsteroid(&(*a)) == true)
                {
                    score += ASTEROID_SCORE;
#if PYTHON
                    shoot_reward += SHOOT_REWARD_ASTEROID;
                    move_reward += 0.3f;
#endif
                    a = list_asteroids->erase(a);
                }

                projectile_detruit = true;
                break;
            }
            else
            {
                ++a;
            }
        }

        if (projectile_detruit)
        {
            p = list_projectiles->erase(p);
        }
        else
        {
            ++p;
        }
    }

    for (auto a = list_asteroids->begin(); a != list_asteroids->end();)
    {
        SDL_Rect asteroid_rect = {a->GetPosition()->x - 25 * a->GetSize(), a->GetPosition()->y - 25 * a->GetSize(), 50 * a->GetSize(), 50 * a->GetSize()};

        if (SDL_PointInRect(player_manager.GetPlayerPositionPtr(), &asteroid_rect))
        {
            int *hp = player_manager.GetPlayerHpPtr();
            *hp = *hp - 1;
#if PYTHON
            move_reward += MOVE_REWARD_COLLISION;
#endif
            if (*hp <= 0)
            {
                statut = GAME_OVER;
#if PYTHON
                move_reward -= 5.0f;
#endif
            }

            player_manager.HandleEffect(a->GetEffect());
            a = list_asteroids->erase(a);
        }
        else
        {
            ++a;
        }
    }
}

#if !PYTHON
void Game::Run()
{
    int fps = 60;
    int desiredDelta = 1000 / fps;

    SDL_Event event = {};

#ifndef __EMSCRIPTEN__
    while (run)
    {
#endif
        unsigned int start = SDL_GetTicks();

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        HandleEvent(event);

        switch (statut)
        {
        case START:
        {
            projectile_manager.Reset();
            enemy_manager.Reset();
            player_manager.Reset();
            score = 0;

            ui_manager.Update(statut);
            ui_manager.Display(renderer, statut);
        }
        break;

        case PLAY:
        {
            ui_manager.Update(statut);
            player_manager.Update(width, height);
            enemy_manager.Update(width, height);
            projectile_manager.Update(width, height);

            CheckCollision();

            ui_manager.Display(renderer, statut);
            enemy_manager.Display(renderer);
            player_manager.Display(renderer);
            projectile_manager.Display(renderer);
        }
        break;

        case PAUSE:
        {
            ui_manager.Update(statut);

            enemy_manager.Display(renderer);
            player_manager.Display(renderer);
            ui_manager.Display(renderer, statut);
        }
        break;

        case GAME_OVER:
        {
            last_score = score;
            ui_manager.Update(statut);
            ui_manager.Display(renderer, statut);
        }
        break;

        case STOP:
        {
            run = false;
        }
        break;
        default:
            break;
        }

        SDL_RenderPresent(renderer);

        int delta = SDL_GetTicks() - start;
        if (delta < desiredDelta)
        {
            SDL_Delay(desiredDelta - delta);
        }
#ifndef __EMSCRIPTEN__
    }
#endif
}

#endif
#if PYTHON

#include <algorithm>

void Game::HandleAIOutput(AIDataOutput _ai_data_output)
{
    player_manager.HandleAIData(_ai_data_output);

    if (ticks % 10 == 0)
    {
        SDL_Point p_pos = *(player_manager.GetPlayerPositionPtr());
        projectile_manager.HandleAIOutput(_ai_data_output, p_pos);

        if (_ai_data_output.shoot)
        {
            int vx = int(_ai_data_output.x * PROJECTILE_SPEED);
            int vy = int(_ai_data_output.y * PROJECTILE_SPEED);
            bool will_hit = false;

            auto *list_asteroids = enemy_manager.GetAsteroidListPtr();
            for (int k = 1; k <= 60 && !will_hit; ++k)
            {
                int px = p_pos.x + vx * k;
                int py = p_pos.y + vy * k;
                if (Utils::IsOutScreen(width, height, {px, py}))
                    break;

                for (auto &a : *list_asteroids)
                {
                    int ax = a.GetPosition()->x + a.GetDirection()->x * k;
                    int ay = a.GetPosition()->y + a.GetDirection()->y * k;
                    int half_size = 25 * a.GetSize();

                    if (px >= ax - half_size && px <= ax + half_size &&
                        py >= ay - half_size && py <= ay + half_size)
                    {
                        will_hit = true;
                        break;
                    }
                }
            }

            if (will_hit)
                shoot_reward += SHOOT_REWARD_ASTEROID;
            else
                shoot_reward -= 0.1f;
        }
        else
        {
            shoot_reward -= 0.05f;
        }
    }
}

AIDataInput Game::GetAIInput()
{
    std::vector<float> inputs;

    SDL_Point *p_pos = player_manager.GetPlayerPositionPtr();
    int p_hp = *(player_manager.GetPlayerHpPtr());

    inputs.push_back(float(p_pos->x) / width);
    inputs.push_back(float(p_pos->y) / height);

    inputs.push_back(float(p_hp));

    auto *asteroids = enemy_manager.GetAsteroidListPtr();
    std::vector<Asteroid *> sorted_asteroids;
    sorted_asteroids.reserve(asteroids->size());

    for (auto &a : *asteroids)
    {
        sorted_asteroids.push_back(&a);
    }

    std::sort(sorted_asteroids.begin(), sorted_asteroids.end(), [p_pos](Asteroid *a, Asteroid *b)
              {
        float distA = std::hypot(a->GetPosition()->x - p_pos->x, a->GetPosition()->y - p_pos->y);
        float distB = std::hypot(b->GetPosition()->x - p_pos->x, b->GetPosition()->y - p_pos->y);
        return distA < distB; });

    const int MAX_ASTEROIDS = 10;
    int count = 0;
    for (auto *a : sorted_asteroids)
    {
        if (count >= MAX_ASTEROIDS)
            break;

        inputs.push_back(static_cast<float>(a->GetPosition()->x - p_pos->x) / width);
        inputs.push_back(static_cast<float>(a->GetPosition()->y - p_pos->y) / height);
        inputs.push_back(static_cast<float>(a->GetDirection()->x) / 10.0f);
        inputs.push_back(static_cast<float>(a->GetDirection()->y) / 10.0f);
        inputs.push_back(static_cast<float>(a->GetSize()) / 3.0f);
        count++;
    }

    while (count < MAX_ASTEROIDS)
    {
        inputs.push_back(0.0f);
        inputs.push_back(0.0f);
        inputs.push_back(0.0f);
        inputs.push_back(0.0f);
        inputs.push_back(0.0f);
        count++;
    }
    inputs.push_back(ticks % 10 == 0 ? 1.f : 0.f);
    AIDataInput data = {inputs, shoot_reward, move_reward, statut == GAME_OVER ? true : false};

    return data;
}

AIDataInput Game::Reset()
{
    player_manager.Reset();
    enemy_manager.Reset();
    projectile_manager.Reset();

    ticks = 0;
    score = 0;
    statut = PLAY;

    return GetAIInput();
}

AIDataInput Game::Step(AIDataOutput _ai_data_output)
{
    if (statut == GAME_OVER)
    {
        return GetAIInput();
    }

    SDL_Event event = {};
    HandleEvent(event);
    shoot_reward = 0.f;
    move_reward = 0.f;

    HandleAIOutput(_ai_data_output);

    player_manager.Update(width, height, _ai_data_output);
    enemy_manager.Update(width, height);
    projectile_manager.Update(width, height);

    SDL_Point *p_pos = player_manager.GetPlayerPositionPtr();

    float norm_x = float(p_pos->x) / width;
    float norm_y = float(p_pos->y) / height;

    float dx = norm_x - 0.5f;
    float dy = norm_y - 0.5f;
    float dist_to_center = std::hypot(dx, dy);

    move_reward += 0.15f * (1.0f - dist_to_center);

    const float border_margin = 0.15f;
    if (norm_x < border_margin || norm_x > (1.0f - border_margin) ||
        norm_y < border_margin || norm_y > (1.0f - border_margin))
    {
        move_reward -= 0.5f;
    }

    CheckCollision();

    if (statut != GAME_OVER)
    {
        move_reward += MOVE_SURVIVING_SCORE;
    }

    ticks++;

    if (show_ia_play)
    {
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        ui_manager.Display(renderer, PLAY);
        enemy_manager.Display(renderer);
        player_manager.Display(renderer);
        projectile_manager.Display(renderer);

        SDL_RenderPresent(renderer);
    }

    return GetAIInput();
}

void Game::ShowAIPlay(bool _show)
{
    show_ia_play = _show;

    if (show_ia_play)
    {
        SDL_ShowWindow(window);
        SDL_RaiseWindow(window);
    }
    else
    {
        SDL_HideWindow(window);
    }
}

std::vector<unsigned char> Game::GetAIInputCNN()
{
    std::vector<unsigned char> pixels(width * height * 3);

    int pitch = width * 3;
    SDL_RenderReadPixels(
        renderer,
        NULL,
        SDL_PIXELFORMAT_RGB24,
        pixels.data(),
        pitch);

    return pixels;
}

std::vector<unsigned char> Game::CNNStep(AIDataOutput _ai_data_output)
{
    if (statut == GAME_OVER)
    {
        return GetAIInputCNN();
    }

    SDL_Event event = {};
    HandleEvent(event);
    shoot_reward = 0.f;
    move_reward = 0.f;

    HandleAIOutput(_ai_data_output);

    player_manager.Update(width, height, _ai_data_output);
    enemy_manager.Update(width, height);
    projectile_manager.Update(width, height);

    SDL_Point *p_pos = player_manager.GetPlayerPositionPtr();

    float norm_x = float(p_pos->x) / width;
    float norm_y = float(p_pos->y) / height;

    float dx = norm_x - 0.5f;
    float dy = norm_y - 0.5f;
    float dist_to_center = std::hypot(dx, dy);

    move_reward += 0.15f * (1.0f - dist_to_center);

    const float border_margin = 0.15f;
    if (norm_x < border_margin || norm_x > (1.0f - border_margin) ||
        norm_y < border_margin || norm_y > (1.0f - border_margin))
    {
        move_reward -= 0.5f;
    }

    CheckCollision();

    if (statut != GAME_OVER)
    {
        move_reward += MOVE_SURVIVING_SCORE;
    }

    ticks++;

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    ui_manager.Display(renderer, PLAY);
    enemy_manager.Display(renderer);
    player_manager.Display(renderer);
    projectile_manager.Display(renderer);

    if (show_ia_play)
    {
        SDL_RenderPresent(renderer);
    }

    return GetAIInputCNN();
}

#endif