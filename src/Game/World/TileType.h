#pragma once

enum class TileType
{
    Empty = 0,
    Floor,
    Wall,
    Platform,
    Entrance,
    Exit,
    ExitDoor = Exit     // Provides the task-required ExitDoor name without breaking existing references to Exit.

};