#include "tilepiece.h"

void tilepiece_initialize_corner(struct TilePiece* tpiece, float current_grid_i,
	float current_grid_j, int grid_max_i, int grid_max_j, float grid_width,
	float grid_height, float grid_start_x, float grid_start_y,
	struct Entity *collidable) {
	tpiece->shape = CORNER;
	tpiece->ori = TOP;
	float center_x = grid_start_x + (current_grid_j * grid_width) + grid_width * 0.5f;
	float center_y = grid_start_y + (current_grid_i * grid_height) + grid_height * 0.5f;

	int collision_index = current_grid_i * grid_max_i + current_grid_j;

	float r1_center_x	= center_x;
	float r1_center_y	= (grid_height * 0.1f) + (grid_start_y + current_grid_i * grid_height);
	float r1_width		= grid_width;
	float r1_height		= grid_height * 0.2f;

	static_RectangleEntity_initialize(&collidable[collision_index * 2 + 0], CP_Vector_Set(r1_center_x, r1_center_y), CP_Vector_Set(r1_width, r1_height));

	float r2_center_x	= (grid_width * 0.1f) + (grid_start_x + current_grid_j * grid_width);
	float r2_center_y	= center_y;
	float r2_width		= grid_width * 0.2f;
	float r2_height		= grid_height;

	static_RectangleEntity_initialize(&collidable[collision_index * 2 + 1], CP_Vector_Set(r2_center_x, r2_center_y), CP_Vector_Set(r2_width, r2_height));
}

void tilepiece_initialize_flat(struct TilePiece* tpiece, float current_grid_i,
	float current_grid_j, int grid_max_i, int grid_max_j, float grid_width,
	float grid_height, float grid_start_x, float grid_start_y,
	struct Entity* collidable) {

	tpiece->shape = FLAT;
	tpiece->ori = TOP;
	float center_x		= grid_start_x + (current_grid_j * grid_width) + grid_width * 0.5f;
	float center_y		= grid_start_y + (current_grid_i * grid_height) + grid_height * 0.5f;

	int collision_index = current_grid_i * grid_max_i + current_grid_j;

	float r1_center_x	= center_x;
	float r1_center_y	= (grid_height * 0.1f) + (grid_start_y + current_grid_i * grid_height);
	float r1_width		= grid_width;
	float r1_height		= grid_height * 0.2f;

	static_RectangleEntity_initialize(&collidable[collision_index * 2 + 0], CP_Vector_Set(r1_center_x, r1_center_y), CP_Vector_Set(r1_width, r1_height));
}

void tilepiece_initialize_door(struct TilePiece* tpiece, float current_grid_i,
	float current_grid_j, int grid_max_i, int grid_max_j, float grid_width,
	float grid_height, float grid_start_x, float grid_start_y,
	struct Entity* collidable) {

	tpiece->shape = DOOR;
	tpiece->ori = TOP;

	int collision_index = current_grid_i * grid_max_i + current_grid_j;

	//point at 10% of the grid is the position x of the first rectangle
	float r1_center_x	= (grid_width * 0.1f) + (grid_start_x + current_grid_j * grid_width);
	float r1_center_y	= (grid_height * 0.1f) + (grid_start_y + current_grid_i * grid_height);
	float r1_width		= grid_width * 0.2f;
	float r1_height		= grid_height * 0.2f;

	static_RectangleEntity_initialize(&collidable[collision_index * 2 + 0], CP_Vector_Set(r1_center_x, r1_center_y), CP_Vector_Set(r1_width, r1_height));

	//point at 90% of the grid is the position x of the second rectangle
	float r2_center_x	= (grid_width * 0.9f) + (grid_start_x + current_grid_j * grid_width);
	float r2_center_y	= (grid_height * 0.1f) + (grid_start_y + current_grid_i * grid_height);
	float r2_width		= grid_width * 0.2f;
	float r2_height		= grid_height * 0.2f;

	static_RectangleEntity_initialize(&collidable[collision_index * 2 + 1], CP_Vector_Set(r2_center_x, r2_center_y), CP_Vector_Set(r2_width, r2_height));
}

void tilepiece_destroy(struct TilePiece* tpiece, float current_grid_i, float current_grid_j, int grid_max_i, int grid_max_j, struct Entity* collidable) {
	tpiece->shape = EMPTY;
	int collision_index = current_grid_i * grid_max_i + current_grid_j;
	entity_destroy(&collidable[collision_index * 2 + 0]);
	entity_destroy(&collidable[collision_index * 2 + 1]);
}

//EMPTY, FLAT, CORNER, DOOR

void turn_left(struct TilePiece* tpiece, float current_grid_i,
	float current_grid_j, int grid_max_i, int grid_max_j, float grid_width,
	float grid_height, float grid_start_x, float grid_start_y, 
	struct Entity* collidable) {
	switch (tpiece->shape)
	{
	case CORNER: {
		tpiece->ori = LEFT;

		float center_x = grid_start_x + (current_grid_j * grid_width) + grid_width * 0.5f;
		float center_y = grid_start_y + (current_grid_i * grid_height) + grid_height * 0.5f;

		int collision_index = current_grid_i * grid_max_i + current_grid_j;

		//r1
		collidable[collision_index * 2 + 0].pos.x  = (grid_width * 0.1f) + (grid_start_x + current_grid_j * grid_width);
		collidable[collision_index * 2 + 0].pos.y  = center_y;
		collidable[collision_index * 2 + 0].area.x = grid_width * 0.2f;
		collidable[collision_index * 2 + 0].area.y = grid_height;

		//r2
		collidable[collision_index * 2 + 1].pos.x  = center_x;
		collidable[collision_index * 2 + 1].pos.y  = (grid_height * 0.9f) + (grid_start_y + current_grid_i * grid_height);
		collidable[collision_index * 2 + 1].area.x = grid_width;
		collidable[collision_index * 2 + 1].area.y = grid_height * 0.2f;

		break;
	}
	case FLAT: {
		tpiece->ori = LEFT;
		float center_x = grid_start_x + (current_grid_j * grid_width) + grid_width * 0.5f;
		float center_y = grid_start_y + (current_grid_i * grid_height) + grid_height * 0.5f;

		int collision_index = current_grid_i * grid_max_i + current_grid_j;
		//r1
		collidable[collision_index * 2 + 0].pos.x  = (grid_width * 0.1f) + (grid_start_x + current_grid_j * grid_width);
		collidable[collision_index * 2 + 0].pos.y  = center_y;
		collidable[collision_index * 2 + 0].area.x = grid_width * 0.2f;
		collidable[collision_index * 2 + 0].area.y = grid_height;
		break;
	}
	case DOOR: {

		tpiece->ori = LEFT;
		int collision_index = current_grid_i * grid_max_i + current_grid_j;
		//point at 10% of the grid is the position y of the first rectangle
		//r1
		collidable[collision_index * 2 + 0].pos.x  = (grid_width * 0.1f) + (grid_start_x + current_grid_j * grid_width);
		collidable[collision_index * 2 + 0].pos.y  = (grid_height * 0.1f) + (grid_start_y + current_grid_i * grid_height);
		collidable[collision_index * 2 + 0].area.x = grid_width * 0.2f;   
		collidable[collision_index * 2 + 0].area.y = grid_height * 0.2f;

		//point at 90% of the grid is the position y of the second rectangle
		//r2
		collidable[collision_index * 2 + 1].pos.x  = (grid_width * 0.1f) + (grid_start_x + current_grid_j * grid_width);
		collidable[collision_index * 2 + 1].pos.y  = (grid_height * 0.9f) + (grid_start_y + current_grid_i * grid_height);
		collidable[collision_index * 2 + 1].area.x = grid_width * 0.2f;
		collidable[collision_index * 2 + 1].area.y = grid_height * 0.2f;

		break;
	}
	default:
		break;
	}
}

void turn_right(struct TilePiece* tpiece, float current_grid_i,
	float current_grid_j, int grid_max_i, int grid_max_j, float grid_width,
	float grid_height, float grid_start_x, float grid_start_y,
	struct Entity* collidable) {
	switch (tpiece->shape)
	{
	case CORNER: {
		tpiece->ori = RIGHT;

		float center_x = grid_start_x + (current_grid_j * grid_width) + grid_width * 0.5f;
		float center_y = grid_start_y + (current_grid_i * grid_height) + grid_height * 0.5f;

		int collision_index = current_grid_i * grid_max_i + current_grid_j;

		//r1
		collidable[collision_index * 2 + 0].pos.x  = center_x;
		collidable[collision_index * 2 + 0].pos.y  = (grid_height * 0.1f) + (grid_start_y + current_grid_i * grid_height);
		collidable[collision_index * 2 + 0].area.x = grid_width;
		collidable[collision_index * 2 + 0].area.y = grid_height * 0.2f;

		//r2
		collidable[collision_index * 2 + 1].pos.x  = (grid_width * 0.9f) + (grid_start_x + current_grid_j * grid_width);
		collidable[collision_index * 2 + 1].pos.y  = center_y;
		collidable[collision_index * 2 + 1].area.x = grid_width * 0.2f;
		collidable[collision_index * 2 + 1].area.y = grid_height;

		break;
	}
	case FLAT: {
		tpiece->ori = RIGHT;
		float center_x = grid_start_x + (current_grid_j * grid_width) + grid_width * 0.5f;
		float center_y = grid_start_y + (current_grid_i * grid_height) + grid_height * 0.5f;

		int collision_index = current_grid_i * grid_max_i + current_grid_j;
		//r1
		collidable[collision_index * 2 + 0].pos.x  = (grid_width * 0.9f) + (grid_start_x + current_grid_j * grid_width);
		collidable[collision_index * 2 + 0].pos.y  = center_y;
		collidable[collision_index * 2 + 0].area.x = grid_width * 0.2f;
		collidable[collision_index * 2 + 0].area.y = grid_height;
		break;
	}
	case DOOR: {

		tpiece->ori = RIGHT;
		int collision_index = current_grid_i * grid_max_i + current_grid_j;
		//point at 10% of the grid is the position y of the first rectangle
		//r1
		collidable[collision_index * 2 + 0].pos.x  = (grid_width * 0.9f) + (grid_start_x + current_grid_j * grid_width);
		collidable[collision_index * 2 + 0].pos.y  = (grid_height * 0.1f) + (grid_start_y + current_grid_i * grid_height);
		collidable[collision_index * 2 + 0].area.x = grid_width * 0.2f;
		collidable[collision_index * 2 + 0].area.y = grid_height * 0.2f;

		//point at 90% of the grid is the position y of the second rectangle
		//r2
		collidable[collision_index * 2 + 1].pos.x  = (grid_width * 0.9f) + (grid_start_x + current_grid_j * grid_width);
		collidable[collision_index * 2 + 1].pos.y  = (grid_height * 0.9f) + (grid_start_y + current_grid_i * grid_height);
		collidable[collision_index * 2 + 1].area.x = grid_width * 0.2f;
		collidable[collision_index * 2 + 1].area.y = grid_height * 0.2f;

		break;
	}
	default:
		break;
	}
}

void turn_bottom(struct TilePiece* tpiece, float current_grid_i,
	float current_grid_j, int grid_max_i, int grid_max_j, float grid_width,
	float grid_height, float grid_start_x, float grid_start_y,
	struct Entity* collidable) {
	switch (tpiece->shape)
	{
	case CORNER: {
		tpiece->ori = BOTTOM;

		float center_x = grid_start_x + (current_grid_j * grid_width) + grid_width * 0.5f;
		float center_y = grid_start_y + (current_grid_i * grid_height) + grid_height * 0.5f;

		int collision_index = current_grid_i * grid_max_i + current_grid_j;

		//r1
		collidable[collision_index * 2 + 0].pos.x  = center_x;
		collidable[collision_index * 2 + 0].pos.y  = (grid_height * 0.9f) + (grid_start_y + current_grid_i * grid_height);
		collidable[collision_index * 2 + 0].area.x = grid_width;
		collidable[collision_index * 2 + 0].area.y = grid_height * 0.2f;

		//r2
		collidable[collision_index * 2 + 1].pos.x  = (grid_width * 0.9f) + (grid_start_x + current_grid_j * grid_width);
		collidable[collision_index * 2 + 1].pos.y  = center_y;
		collidable[collision_index * 2 + 1].area.x = grid_width * 0.2f;
		collidable[collision_index * 2 + 1].area.y = grid_height;

		break;
	}
	case FLAT: {
		tpiece->ori = BOTTOM;
		float center_x = grid_start_x + (current_grid_j * grid_width) + grid_width * 0.5f;
		float center_y = grid_start_y + (current_grid_i * grid_height) + grid_height * 0.5f;

		int collision_index = current_grid_i * grid_max_i + current_grid_j;
		//r1
		collidable[collision_index * 2 + 0].pos.x  = center_x;
		collidable[collision_index * 2 + 0].pos.y  = (grid_height * 0.9f) + (grid_start_y + current_grid_i * grid_height);
		collidable[collision_index * 2 + 0].area.x = grid_width;
		collidable[collision_index * 2 + 0].area.y = grid_height * 0.2f;
		break;
	}
	case DOOR: {

		tpiece->ori = BOTTOM;
		int collision_index = current_grid_i * grid_max_i + current_grid_j;
		//point at 10% of the grid is the position y of the first rectangle
		//r1
		collidable[collision_index * 2 + 0].pos.x  = (grid_width * 0.1f) + (grid_start_x + current_grid_j * grid_width);
		collidable[collision_index * 2 + 0].pos.y  = (grid_height * 0.9f) + (grid_start_y + current_grid_i * grid_height);
		collidable[collision_index * 2 + 0].area.x = grid_width * 0.2f;
		collidable[collision_index * 2 + 0].area.y = grid_height * 0.2f;

		//point at 90% of the grid is the position y of the second rectangle
		//r2
		collidable[collision_index * 2 + 1].pos.x = (grid_width * 0.9f) + (grid_start_x + current_grid_j * grid_width);
		collidable[collision_index * 2 + 1].pos.y = (grid_height * 0.9f) + (grid_start_y + current_grid_i * grid_height);
		collidable[collision_index * 2 + 1].area.x = grid_width * 0.2f;
		collidable[collision_index * 2 + 1].area.y = grid_height * 0.2f;

		break;
	}
	default:
		break;
	}
}

void turn_top(struct TilePiece* tpiece, float current_grid_i,
	float current_grid_j, int grid_max_i, int grid_max_j, float grid_width,
	float grid_height, float grid_start_x, float grid_start_y,
	struct Entity* collidable) {
	switch (tpiece->shape)
	{
	case CORNER: {
		tpiece->ori = TOP;

		float center_x = grid_start_x + (current_grid_j * grid_width) + grid_width * 0.5f;
		float center_y = grid_start_y + (current_grid_i * grid_height) + grid_height * 0.5f;

		int collision_index = current_grid_i * grid_max_i + current_grid_j;

		//r1
		collidable[collision_index * 2 + 0].pos.x  = center_x;
		collidable[collision_index * 2 + 0].pos.y  = (grid_height * 0.1f) + (grid_start_y + current_grid_i * grid_height);
		collidable[collision_index * 2 + 0].area.x = grid_width;
		collidable[collision_index * 2 + 0].area.y = grid_height * 0.2f;

		//r2
		collidable[collision_index * 2 + 1].pos.x  = (grid_width * 0.1f) + (grid_start_x + current_grid_j * grid_width);
		collidable[collision_index * 2 + 1].pos.y  = center_y;
		collidable[collision_index * 2 + 1].area.x = grid_width * 0.2f;
		collidable[collision_index * 2 + 1].area.y = grid_height;

		break;
	}
	case FLAT: {
		tpiece->ori = TOP;
		float center_x = grid_start_x + (current_grid_j * grid_width) + grid_width * 0.5f;
		float center_y = grid_start_y + (current_grid_i * grid_height) + grid_height * 0.5f;

		int collision_index = current_grid_i * grid_max_i + current_grid_j;
		//r1
		collidable[collision_index * 2 + 0].pos.x  = center_x;
		collidable[collision_index * 2 + 0].pos.y  = (grid_height * 0.1f) + (grid_start_y + current_grid_i * grid_height);
		collidable[collision_index * 2 + 0].area.x = grid_width;
		collidable[collision_index * 2 + 0].area.y = grid_height * 0.2f;
		break;
	}
	case DOOR: {

		tpiece->ori = TOP;
		int collision_index = current_grid_i * grid_max_i + current_grid_j;
		//point at 10% of the grid is the position y of the first rectangle
		//r1
		collidable[collision_index * 2 + 0].pos.x = (grid_width * 0.1f) + (grid_start_x + current_grid_j * grid_width);
		collidable[collision_index * 2 + 0].pos.y = (grid_height * 0.1f) + (grid_start_y + current_grid_i * grid_height);
		collidable[collision_index * 2 + 0].area.x = grid_width * 0.2f;
		collidable[collision_index * 2 + 0].area.y = grid_height * 0.2f;

		//point at 90% of the grid is the position y of the second rectangle
		//r2
		collidable[collision_index * 2 + 1].pos.x = (grid_width * 0.9f) + (grid_start_x + current_grid_j * grid_width);
		collidable[collision_index * 2 + 1].pos.y = (grid_height * 0.1f) + (grid_start_y + current_grid_i * grid_height);
		collidable[collision_index * 2 + 1].area.x = grid_width * 0.2f;
		collidable[collision_index * 2 + 1].area.y = grid_height * 0.2f;

		break;
	}
	default:
		break;
	}
}