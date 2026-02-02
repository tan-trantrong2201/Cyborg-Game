#include "entity.h"

const int Entity::DIR_UP = 0, Entity::DIR_DOWN = 1, Entity::DIR_LEFT = 2, Entity::DIR_RIGHT= 3, Entity::DIR_NONE = -1;

void Entity::update() { ; }
void Entity::draw() {
	
	if (currentFrame != NULL && active){
		currentFrame->Draw(animSet->spriteSheet, x - Globals::camera.x, y - Globals::camera.y);
	}
	//draw collsionBox
	if (solid && Globals::debugging){
		
		SDL_SetRenderDrawColor(Globals::renderer, 255, 0, 0, SDL_ALPHA_OPAQUE);
		SDL_RenderDrawRect(Globals::renderer, &collisionBox);
	}
}

void Entity::move(float angle){
	moving = true;
	moveSpeed = moveSpeedMax;
	this->angle = angle;

	int newDirection = angleToDirection(angle);
	
	if (direction != newDirection){
		direction = newDirection;
		changeAnimation(state, false);
	}
}
void Entity::updateMovement(){
	updateCollisionBox();
	
	lastCollisionBox = collisionBox;

	//reset total moves
	totalXMove = 0;
	totalYMove = 0;

	if (moveSpeed > 0){
		
		float moveDist = moveSpeed*(TimeController::timeController.dT)*moveLerp;
		if (moveDist > 0)
		{
			//xmove = distance * cos(angle in radians)
			float xMove = moveDist*(cos(angle*Globals::PI / 180));
			//ymove = distance * sin(angle in radians)
			float yMove = moveDist*(sin(angle*Globals::PI / 180));

			x += xMove;
			y += yMove;

			totalXMove = xMove;
			totalYMove = yMove;

			if (!moving)
				moveSpeed -= moveDist;
		}
	}
	
	if (slideAmount > 0){
		float slideDist = slideAmount*TimeController::timeController.dT*moveLerp;
		if (slideDist > 0){
			float xMove = slideDist*(cos(slideAngle*Globals::PI / 180));
			float yMove = slideDist*(sin(slideAngle*Globals::PI / 180));

			x += xMove;
			y += yMove;

			totalXMove += xMove;
			totalYMove += yMove;
			slideAmount -= slideDist;
		}
		else
		{
			slideAmount = 0;
		}
	}
	
	updateCollisionBox();
	
	SDL_UnionRect(&collisionBox, &lastCollisionBox, &collisionBox);
}
void Entity::updateCollisionBox(){
	collisionBox.x = x - collisionBox.w / 2;
	collisionBox.y = y + collisionBoxYOffset;
	collisionBox.w = collisionBoxW;
	collisionBox.h = collisionBoxH;
}

void Entity::updateCollisions(){
	if (active && collideWithSolids && (moveSpeed > 0 || slideAmount > 0)){
		
		list<Entity*> collisions;

		
		for (auto entity = Entity::entities.begin(); entity != Entity::entities.end(); entity++){
			
			if ((*entity)->active 
				
				&& (*entity)->solid 
				&& Entity::checkCollision(collisionBox, (*entity)->collisionBox)){

				collisions.push_back(*entity);

			}
		}
		
		if (collisions.size() > 0){
			updateCollisionBox();

			float collisionTime = 1; 
			float normalX, normalY; 

			
			SDL_Rect startingCollisionBox = lastCollisionBox;

			
			for (auto entity = collisions.begin(); entity != collisions.end(); entity++){
				
				float tmpNormalX, tmpNormalY;
				float tmpCollisionTime = SweptAABB(startingCollisionBox, totalXMove, totalYMove, (*entity)->collisionBox, tmpNormalX, tmpNormalY);

				
				if (tmpCollisionTime < collisionTime){
					collisionTime = tmpCollisionTime;
					normalX = tmpNormalX;
					normalY = tmpNormalY;
				}
			}
			
			if (collisionTime < 1.0f){
				
				if (dieOnSolids)
				{
					crashOntoSolid();
				}

				
				startingCollisionBox.x += totalXMove * collisionTime;
				startingCollisionBox.y += totalYMove * collisionTime;

				
				float remainingTime = 1.0f - collisionTime;
				
				x = startingCollisionBox.x + startingCollisionBox.w / 2;
				y = startingCollisionBox.y - collisionBoxYOffset;
				
				float dotProd = (totalXMove * normalY + totalYMove * normalX)*remainingTime;
				totalXMove = dotProd * normalY;
				totalYMove = dotProd * normalX;
				x += totalXMove;
				y += totalYMove;
				
				lastCollisionBox = startingCollisionBox;
				
				updateCollisionBox();

				
				updateCollisions();

			}
		}
	}
}


float Entity::SweptAABB(SDL_Rect movingBox, float vx, float vy, SDL_Rect otherBox, float &normalX, float &normalY){

	float xInvEntry, yInvEntry;
	float xInvExit, yInvExit;

	
	if (vx > 0.0f){
		xInvEntry = otherBox.x - (movingBox.x + movingBox.w);
		xInvExit = (otherBox.x + otherBox.w) - movingBox.x;
	}
	else
	{
		xInvEntry = (otherBox.x + otherBox.w) - movingBox.x;
		xInvExit = otherBox.x - (movingBox.x + movingBox.w);
	}

	if (vy > 0.0f){
		yInvEntry = otherBox.y - (movingBox.y + movingBox.h);
		yInvExit = (otherBox.y + otherBox.h) - movingBox.y;
	}
	else
	{
		yInvEntry = (otherBox.y + otherBox.h) - movingBox.y;
		yInvExit = otherBox.y - (movingBox.y + movingBox.h);
	}

	
	float xEntry, yEntry;
	float xExit, yExit;

	if (vx == 0.0f){
		xEntry = -std::numeric_limits<float>::infinity();
		xExit = std::numeric_limits<float>::infinity();
	}
	else
	{
		xEntry = xInvEntry / vx;
		xExit = xInvExit / vx;
	}

	if (vy == 0.0f){
		yEntry = -std::numeric_limits<float>::infinity();
		yExit = std::numeric_limits<float>::infinity();
	}
	else
	{
		yEntry = yInvEntry / vy;
		yExit = yInvExit / vy;
	}

	
	float entryTime = std::max(xEntry, yEntry);
	float exitTime = std::min(xExit, yExit);

	
	if (entryTime > exitTime || xEntry < 0.0f && yEntry < 0.0f || xEntry > 1.0f || yEntry > 1.0f){
		normalX = 0.0f; //no x normal
		normalY = 0.0f; //no y normal
		return 1.0f; //moved full distance, no collisions
	}
	else
	{
		
		if (xEntry > yEntry){
			
			if (xInvEntry < 0.0f){
				normalX = 1; 
				normalY = 0;
			}
			else
			{
				normalX = -1; 
				normalY = 0;
			}
		}
		else
		{
			
			if (yInvEntry < 0.0f){
				normalX = 0;
				normalY = 1;
			}
			else
			{
				normalX = 0;
				normalY = -1;
			}
		}

		
		return entryTime;
	}
}


float Entity::distanceBetweenTwoRects(SDL_Rect &r1, SDL_Rect &r2){
	SDL_Point e1, e2;
	e1.x = r1.x + r1.w / 2;
	e1.y = r1.y + r1.h / 2;

	e2.x = r2.x + r2.w / 2;
	e2.y = r2.y + r2.h / 2;

	float d = abs(sqrt(pow(e2.x - e1.x, 2) + pow(e2.y - e1.y, 2)));
	return d;
}
float Entity::distanceBetweenTwoEntities(Entity *e1, Entity *e2){
	float d = abs(sqrt(pow(e2->x - e1->x, 2) + pow(e2->y - e1->y, 2)));
	return d;
}
float Entity::distanceBetweenTwoPoints(float cx1, float cy1, float cx2, float cy2){
	float d = abs( sqrt( pow(cx2 - cx1, 2) + pow(cy2 - cy1, 2) ) );
	return d;
}

float Entity::angleBetweenTwoEntities(Entity *e1, Entity *e2){
	float dx, dy;
	float x1 = e1->x, y1 = e1->y, x2 = e2->x, y2 = e2->y;
	
	dx = x2 - x1;
	dy = y2 - y1;

	return atan2(dy, dx) * 180 / Globals::PI;
}
bool Entity::checkCollision(SDL_Rect cbox1, SDL_Rect cbox2){
	SDL_Rect intersection;
	if (SDL_IntersectRect(&cbox1, &cbox2, &intersection))
	{
		return true;
	}

	

	return false;
}
int Entity::angleToDirection(float angle){
	if ((angle >= 0 && angle <= 45) || angle >= 315 && angle <= 360)
		return DIR_RIGHT;
	else if (angle >= 45 && angle <= 135)
		return DIR_DOWN;
	else if (angle >= 135 && angle <= 225)
		return DIR_LEFT;
	else
		return DIR_UP;
}
float Entity::angleBetweenTwoPoints(float cx1, float cy1, float cx2, float cy2){
	float dx = cx2 - cx1;
	float dy = cy2 - cy1;

	return atan2(dy, dx) * 180 / Globals::PI;
}
float Entity::angleBetweenTwoRects(SDL_Rect &r1, SDL_Rect &r2){
	float cx1 = r1.x + (r1.w / 2);
	float cy1 = r1.y + (r1.h / 2);

	float cx2 = r2.x + (r2.w / 2);
	float cy2 = r2.y + (r2.h / 2);

	return angleBetweenTwoPoints(cx1, cy1, cx2, cy2);
}


list<Entity*> Entity::entities;
bool Entity::EntityCompare(const Entity* const &a, const Entity * const &b){
	if (a != 0 && b != 0)
	{
		return (a->y < b->y);
	}
	else
	{
		return false;
	}
}
void Entity::removeInactiveEntitiesFromList(list<Entity*> *entityList, bool deleteEntities){
	for (auto entity = entityList->begin(); entity != entityList->end();){
		//if entity is not active
		if (!(*entity)->active){
			if (deleteEntities)
				delete (*entity);
			entity = entityList->erase(entity);
		}
		else
		{
			entity++;
		}
	}
}
void Entity::removeAllFromList(list<Entity*> *entityList, bool deleteEntities){
	for (auto entity = entityList->begin(); entity != entityList->end();){
		if (deleteEntities)
			delete (*entity);
		entity = entityList->erase(entity);
	}
}