//AUTHOR:	 Wai Pyoo Ooo
//EMAIL:	 w.phyooo@digipen.edu

#ifndef TILE_PIECE_HEADER
#define TILE_PIECE_HEADER

#include "Entity.h"
enum tilepieceshape { EMPTY, CORNER, FLAT, DOOR };
enum orientation { TOP, BOTTOM, LEFT, RIGHT };

typedef struct TilePiece {
	enum tilepieceshape shape;
	enum orientation ori;
}TilePiece;

void tilepiece_initialize_corner(TilePiece* tpiece, int current_grid_i,
	int current_grid_j, int grid_max_i,int grid_max_j, float grid_width, 
	float grid_height, float grid_start_x,float grid_start_y,
	Entity *collidable);

void tilepiece_initialize_flat(TilePiece* tpiece, int current_grid_i,
	int current_grid_j, int grid_max_i, int grid_max_j, float grid_width,
	float grid_height, float grid_start_x, float grid_start_y,
	Entity* collidable);

void tilepiece_initialize_door(TilePiece* tpiece, int current_grid_i,
	int current_grid_j, int grid_max_i, int grid_max_j, float grid_width,
	float grid_height, float grid_start_x, float grid_start_y,
	Entity* collidable);

void tilepiece_destroy(TilePiece* tpiece, int current_grid_i,
	int current_grid_j, int grid_max_i, int grid_max_j ,Entity* collidable);

void turn_left(TilePiece* tpiece, int current_grid_i,
	int current_grid_j, int grid_max_i, int grid_max_j, float grid_width,
	float grid_height, float grid_start_x, float grid_start_y,Entity* collidable);

void turn_right(TilePiece* tpiece, int current_grid_i,
	int current_grid_j, int grid_max_i, int grid_max_j, float grid_width,
	float grid_height, float grid_start_x, float grid_start_y,
	Entity* collidable);

void turn_bottom(TilePiece* tpiece, int current_grid_i,
	int current_grid_j, int grid_max_i, int grid_max_j, float grid_width,
	float grid_height, float grid_start_x, float grid_start_y,
	Entity* collidable);

void turn_top(TilePiece* tpiece, int current_grid_i,
	int current_grid_j, int grid_max_i, int grid_max_j, float grid_width,
	float grid_height, float grid_start_x, float grid_start_y,
	Entity* collidable);

#endif // !TILE_PIECE_HEADER
