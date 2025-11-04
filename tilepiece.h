#pragma once
#ifndef TILE_PIECE_HEADER
#define TILE_PIECE_HEADER

#include "Entity.h"
typedef enum tilepieceshape { EMPTY, FLAT, CORNER, DOOR };
typedef enum orientation { TOP, BOTTOM, LEFT, RIGHT };

typedef struct TilePiece {
	enum tilepieceshape shape;
	enum orientation ori;
	struct Entity r1, r2;
};

void tilepiece_initialize_corner(struct TilePiece* tpiece, float current_grid_i,
	float current_grid_j, int grid_max_i,int grid_max_j, float grid_width, 
	float grid_height, float grid_start_x,float grid_start_y,
	struct Entity *collidable);

void tilepiece_initialize_flat(struct TilePiece* tpiece, float current_grid_i,
	float current_grid_j, int grid_max_i, int grid_max_j, float grid_width,
	float grid_height, float grid_start_x, float grid_start_y,
	struct Entity* collidable);

void tilepiece_initialize_door(struct TilePiece* tpiece, float current_grid_i,
	float current_grid_j, int grid_max_i, int grid_max_j, float grid_width,
	float grid_height, float grid_start_x, float grid_start_y,
	struct Entity* collidable);

void tilepiece_destroy(struct TilePiece* tpiece, float current_grid_i,
	float current_grid_j, int grid_max_i, int grid_max_j ,struct Entity* collidable);

#endif // !TILE_PIECE_HEADER
