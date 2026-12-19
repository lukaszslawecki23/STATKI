#pragma once
#include <SDL3/SDL.h>
#include <vector>

enum class CellState { Empty, Ship, Hit, Miss, Sunk };

enum class ShotResult { Invalid, Miss, Hit, Sunk };

struct Ship
{
    int lenght;
    int hits = 0;

    int startRow;
    int startCol;
    bool horizontal;

    bool isSunk() const
    {
        return hits >= lenght;
    }

    bool contains(int row, int col) const
    {
        if (horizontal)
        {
            return row == startRow && col >= startCol && col < startCol + lenght;
        }

        return col == startCol && row >= startRow && row < startRow + lenght;
    }
};

class Board
{
    private:
        static constexpr int gridSize = 10;
        int offset_x;
        int offset_y;
        int cell_size = 50;
        int gap = 2;
        int step = cell_size + gap;
        bool enemy;

        CellState cells[gridSize][gridSize] = {};

        std::vector<Ship> fleet;
        std::vector<int> unplacedShips = {4, 3, 3, 2, 2, 2, 1, 1, 1, 1};

    public:
        Board(int x, int y, bool isEnemy);
        void handleClick(float mouseX, float mouseY);
        void clear();
        ShotResult shoot(int row, int col);
        bool canPlaceShip(int row, int col, int lenght, bool horizontal) const;
        bool placeShip(int row, int col, int lenght, bool horizontal);
        bool sunkFleet() const;
        void setShip(int row, int col) { cells[row][col] = CellState::Ship; }
        void randomShips();
        void render(SDL_Renderer* renderer, bool hideShips = false) const;
        bool screenToGrid(float mouseX, float mouseY, int& outRow, int& outCol) const;
        void renderPlacementPreview(SDL_Renderer* renderer, int row, int col, int length, bool horizontal) const;

        int getGridSize() const { return gridSize; }
};