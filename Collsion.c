#include "Collision.h"

int CollisionResolveCTC(struct Entity* entity1, struct Entity* entity2) {
	float r1 = entity1->diameter * 0.5f;
	float r2 = entity2->diameter * 0.5f;
	float radii = r1 + r2;
	float dx = entity1->pos.x - entity2->pos.x;
	float dy = entity1->pos.y - entity2->pos.y;

	entity1->velocity.x = -entity1->velocity.x;
	entity1->velocity.y = -entity1->velocity.y;

	entity2->velocity.x = entity1->velocity.x;
	entity2->velocity.y = entity1->velocity.y;
}