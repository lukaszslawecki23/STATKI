#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>
#include <vector>
#include "board.hpp"

struct Button
{
    SDL_FRect rect;
    SDL_Texture* texture = nullptr;
    SDL_Texture* hoverTexture = nullptr;
    bool isHovered = false;

    bool loadTexture(SDL_Renderer* renderer, const char* path, const char* hoverPath = nullptr)
    {
        texture = IMG_LoadTexture(renderer, path);
        if (!texture)
        {
            SDL_Log("Błąd ładowania tekstury %s: %s", path, SDL_GetError());
            return false;
        }

        if (hoverPath)
        {
            hoverTexture = IMG_LoadTexture(renderer, hoverPath);
            if (!hoverTexture)
            {
                SDL_Log("Błąd ładowania tekstury hover %s: %s", hoverPath, SDL_GetError());
            }
        }

        return true;
    }

    bool contains(float mouseX, float mouseY) const
    {
        SDL_FPoint point = { mouseX, mouseY };
        return SDL_PointInRectFloat(&point, &rect);
    }

    void render(SDL_Renderer* renderer) const
    {
        if (!texture) return;

        if (isHovered && hoverTexture)
        {
            SDL_RenderTexture(renderer, hoverTexture, nullptr, &rect);
            return;
        }

        SDL_RenderTexture(renderer, texture, nullptr, &rect);
    }

    void destroy() {
        if (texture) {
            SDL_DestroyTexture(texture);
            texture = nullptr;
        }
        if (hoverTexture) {
            SDL_DestroyTexture(hoverTexture);
            hoverTexture = nullptr;
        }
    }
};

enum class GameState
{
    MainMenu,
    Playing,
    Paused,
    PlacingShips
};

struct AppState {
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;

    GameState currentState = GameState::MainMenu;

    Board playerBoard{300, 330, false};
    Board enemyBoard{1102, 330, true};

    Button startButton{ {780.0f, 440.0f, 360.0f, 90.0f} };
    Button resumeButton{ {780.0f, 440.0f, 360.0f, 90.0f} };
    Button quitButton{ {780.0f, 540.0f, 360.0f, 90.0f} };

    std::vector<int> shipsToPlace = {4, 3, 3, 2, 2, 2, 1, 1, 1, 1};
    int currentShipIndex = 0;
    bool placementHorizontal = true;
    int hoverRow = -1;
    int hoverCol = -1;
};

SDL_AppResult SDL_AppInit(void** appstate, int argc, char* argv[]) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Błąd inicjalizacji SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    AppState* state = new AppState();
    if (!SDL_CreateWindowAndRenderer("Statki", 1920, 1080, 0, &state->window, &state->renderer)) {
        SDL_Log("Błąd tworzenia okna: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    state->startButton.loadTexture(state->renderer, "assets/startButton.png", "assets/startButtonHover.png");
    state->resumeButton.loadTexture(state->renderer, "assets/resumeButton.png", "assets/resumeButtonHover.png");
    state->quitButton.loadTexture(state->renderer, "assets/quitButton.png", "assets/quitButtonHover.png");

    *appstate = state;
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void* appstate, SDL_Event* event) {
    AppState* state = static_cast<AppState*>(appstate);

    if (event->type == SDL_EVENT_QUIT) {
        return SDL_APP_SUCCESS;
    }

    switch (state->currentState)
    {
        case GameState::MainMenu:
            if (event->type == SDL_EVENT_MOUSE_MOTION)
            {
                state->startButton.isHovered = state->startButton.contains(event->motion.x, event->motion.y);
                state->quitButton.isHovered = state->quitButton.contains(event->motion.x, event->motion.y);
            }
            else if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN && event->button.button == SDL_BUTTON_LEFT)
            {
                if (state->startButton.contains(event->button.x, event->button.y))
                {
                    state->playerBoard.clear();
                    state->enemyBoard.randomShips();
                    state->currentShipIndex = 0;
                    state->placementHorizontal = true;
                    state->hoverRow = -1;
                    state->hoverCol = -1;

                    state->currentState = GameState::PlacingShips;
                }
                else if (state->quitButton.contains(event->button.x, event->button.y))
                {
                    return SDL_APP_SUCCESS;
                }
            }
            break;

        case GameState::PlacingShips:
            if (event->type == SDL_EVENT_MOUSE_MOTION)
            {
                if (!state->playerBoard.screenToGrid(event->motion.x, event->motion.y, state->hoverRow, state->hoverCol))
                {
                    state->hoverRow = -1;
                    state->hoverCol = -1;
                }
            }
            else if (event->type == SDL_EVENT_KEY_DOWN && event->key.key == SDLK_R)
            {
                state->placementHorizontal = !state->placementHorizontal;
            }
            else if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN && event->button.button == SDL_BUTTON_LEFT)
            {
                if (state->hoverRow != -1 && state->currentShipIndex < static_cast<int>(state->shipsToPlace.size()))
                {
                    int length = state->shipsToPlace[state->currentShipIndex];
                    if (state->playerBoard.placeShip(state->hoverRow, state->hoverCol, length, state->placementHorizontal))
                    {
                        state->currentShipIndex++;

                        if (state->currentShipIndex >= static_cast<int>(state->shipsToPlace.size()))
                        {
                            state->currentState = GameState::Playing;
                        }
                    }
                }
            }
            break;

        case GameState::Playing:
            if (event->type == SDL_EVENT_KEY_DOWN && event->key.key == SDLK_ESCAPE)
            {
                state->currentState = GameState::Paused;
            }
            else if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN && event->button.button == SDL_BUTTON_LEFT)
            {
                state->enemyBoard.handleClick(event->button.x, event->button.y);
            }
            break;

        case GameState::Paused:
            if (event->type == SDL_EVENT_MOUSE_MOTION)
            {
                state->quitButton.isHovered = state->quitButton.contains(event->motion.x, event->motion.y);
                state->resumeButton.isHovered = state->resumeButton.contains(event->motion.x, event->motion.y);
            }
            else if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN && event->button.button == SDL_BUTTON_LEFT)
            {
                if (state->resumeButton.contains(event->button.x, event->button.y))
                {
                    state->currentState = GameState::Playing;
                }
                else if (state->quitButton.contains(event->button.x, event->button.y))
                {
                    return SDL_APP_SUCCESS;
                }
            }

            if (event->type == SDL_EVENT_KEY_DOWN && event->key.key == SDLK_ESCAPE)
            {
                state->currentState = GameState::Playing;
            }
            break;
    }

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void* appstate) {
    AppState* state = static_cast<AppState*>(appstate);

    SDL_SetRenderDrawColor(state->renderer, 25, 130, 200, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(state->renderer);

    if (state->currentState == GameState::MainMenu)
    {
        state->startButton.render(state->renderer);
        state->quitButton.render(state->renderer);
    }
    else if (state->currentState == GameState::PlacingShips)
    {
        state->playerBoard.render(state->renderer, false);
        state->enemyBoard.render(state->renderer, true);

        if (state->hoverRow != -1 && state->currentShipIndex < static_cast<int>(state->shipsToPlace.size()))
        {
            int length = state->shipsToPlace[state->currentShipIndex];
            state->playerBoard.renderPlacementPreview(
                state->renderer, state->hoverRow, state->hoverCol, length, state->placementHorizontal
            );
        }

        SDL_SetRenderScale(state->renderer, 2.5f, 2.5f);
        SDL_SetRenderDrawColor(state->renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
        SDL_RenderDebugText(state->renderer, 120.0f, 80.0f, "ROZSTAW STATKI (LPM - postaw, R - obroc)");
        SDL_SetRenderScale(state->renderer, 1.0f, 1.0f);
    }
    else if (state->currentState == GameState::Playing)
    {
        state->playerBoard.render(state->renderer, false);
        state->enemyBoard.render(state->renderer, true);

        if (state->enemyBoard.sunkFleet())
        {
            state->currentState = GameState::MainMenu;
        }
    }
    else if (state->currentState == GameState::Paused)
    {
        state->resumeButton.render(state->renderer);
        state->quitButton.render(state->renderer);
    }

    SDL_RenderPresent(state->renderer);
    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void* appstate, SDL_AppResult result) {
    AppState* state = static_cast<AppState*>(appstate);
    if (state) {
        state->startButton.destroy();
        state->quitButton.destroy();
        state->resumeButton.destroy();
        SDL_DestroyRenderer(state->renderer);
        SDL_DestroyWindow(state->window);
        delete state;
    }
}