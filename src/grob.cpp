#include "grob.h"

const string Grob::GROB_ANIM_UP = "up";
const string Grob::GROB_ANIM_DOWN = "down";
const string Grob::GROB_ANIM_LEFT = "left";
const string Grob::GROB_ANIM_RIGHT = "right";
const string Grob::GROB_ANIM_IDLE_UP = "idleUp";
const string Grob::GROB_ANIM_IDLE_DOWN = "idleDown";
const string Grob::GROB_ANIM_IDLE_LEFT = "idleLeft";
const string Grob::GROB_ANIM_IDLE_RIGHT = "idleRight";
const string Grob::GROB_ANIM_DIE = "die";

const int Grob::GROB_STATE_IDLE = 0;
const int Grob::GROB_STATE_MOVE = 1;
const int Grob::GROB_STATE_DEAD = 2;

int Grob::grobsKilled = 0;


Grob::Grob(AnimationSet *animSet){

	this->animSet = animSet;

	type = "enemy";

	
	x = Globals::ScreenWidth / 2;
	y = Globals::ScreenHeight / 2;
	moveSpeed = 0;
	moveSpeedMax = 20;
	hp = hpMax = 1;
	damage = 0;
	collisionBoxW = 18;
	collisionBoxH = 16;
	collisionBox.w = collisionBoxW;
	collisionBox.h = collisionBoxH;

	collisionBoxYOffset = -14;

	direction = DIR_DOWN;

	changeAnimation(GROB_STATE_IDLE, true);

	updateCollisionBox();
}
void Grob::update(){
	
	if (hp < 1 && state != GROB_STATE_DEAD){
		changeAnimation(GROB_STATE_DEAD, true);
		moving = false;
		die();
	}

	think();

	
	updateCollisionBox();
	
	updateMovement();

	
	updateCollisions();

	
	updateHitBox();
	updateDamages();

	
	updateAnimation();
	
	updateInvincibleTimer();
}

void Grob::think(){
	if (state == GROB_STATE_IDLE || state == GROB_STATE_MOVE){
		thinkTimer -= TimeController::timeController.dT;

		if (thinkTimer <= 0){
			
			thinkTimer = 0.5;
			int action = rand() % 10;
			
			if (action < 3){
				
				
				angle = rand() % 360; 
				moving = true;
				changeAnimation(GROB_STATE_MOVE, state != GROB_STATE_MOVE);
					
			}
			else
			{
				
				moving = false;
				changeAnimation(GROB_STATE_IDLE, true);
			}

		}
	}

	if (state == GROB_STATE_MOVE)
		move(angle);
}

void Grob::die(){
	moving = false;
	state = GROB_STATE_DEAD;
	changeAnimation(state, true);
	SoundManager::soundManager.playSound("enemyDie");

	
	Grob::grobsKilled++;
}

void Grob::changeAnimation(int newState, bool resetFrameToBegging){
	state = newState;
	if (state == GROB_STATE_IDLE)
	{
		if (direction == DIR_DOWN)
			currentAnim = animSet->getAnimation(GROB_ANIM_IDLE_DOWN);
		if (direction == DIR_UP)
			currentAnim = animSet->getAnimation(GROB_ANIM_IDLE_UP);
		if (direction == DIR_LEFT)
			currentAnim = animSet->getAnimation(GROB_ANIM_IDLE_LEFT);
		if (direction == DIR_RIGHT)
			currentAnim = animSet->getAnimation(GROB_ANIM_IDLE_RIGHT);
	}
	else if (state == GROB_STATE_MOVE)
	{
		if (direction == DIR_DOWN)
			currentAnim = animSet->getAnimation(GROB_ANIM_DOWN);
		if (direction == DIR_UP)
			currentAnim = animSet->getAnimation(GROB_ANIM_UP);
		if (direction == DIR_LEFT)
			currentAnim = animSet->getAnimation(GROB_ANIM_LEFT);
		if (direction == DIR_RIGHT)
			currentAnim = animSet->getAnimation(GROB_ANIM_RIGHT);
	}
	else if (state == GROB_STATE_DEAD)
	{
		
		currentAnim = animSet->getAnimation(GROB_ANIM_DIE);
	}

	if (resetFrameToBegging)
		currentFrame = currentAnim->getFrame(0);
	else
		currentFrame = currentAnim->getFrame(currentFrame->frameNumber); 

}

void Grob::updateAnimation(){
	if (currentFrame == NULL || currentAnim == NULL)
		return; 

	
	if (state == GROB_STATE_MOVE && !moving){
		changeAnimation(GROB_STATE_IDLE, true);
	}
	
	if (state != GROB_STATE_MOVE && moving){
		changeAnimation(GROB_STATE_MOVE, true);
	}

	frameTimer += TimeController::timeController.dT;
	
	if (frameTimer >= currentFrame->duration)
	{
		
		if (currentFrame->frameNumber == currentAnim->getEndFrameNumber())
		{
			
			if (state == GROB_STATE_DEAD)
			{
				frameTimer = 0;
				
				if (hp > 0)
					changeAnimation(GROB_STATE_MOVE, true);
				else
					active = false;
			}
			else
			{
				
				currentFrame = currentAnim->getFrame(0);
			}

		}
		else
		{
			
			currentFrame = currentAnim->getNextFrame(currentFrame);
		}
		frameTimer = 0; 
	}
}

void Grob::updateHitBox(){
	
	hitBox.w = collisionBox.w + 2;
	hitBox.h = collisionBox.h + 2;
	hitBox.x = collisionBox.x - 1;
	hitBox.y = collisionBox.y - 1;
	if (hp > 0)
		damage = 10;
	else
		damage = 0;
}

void Grob::updateDamages(){
	if (active && hp > 0 && invincibleTimer <= 0){
		for (auto entity = Entity::entities.begin(); entity != Entity::entities.end(); entity++)
		{
			if ((*entity)->active && (*entity)->type == "hero"){
				
				LivingEntity* enemy = (LivingEntity*)(*entity);

				if (enemy->damage > 0 && Entity::checkCollision(collisionBox, enemy->hitBox)){
					enemy->hitLanded(this); 
					hp -= enemy->damage;

					if (hp > 0){
						SoundManager::soundManager.playSound("enemyHit");
						invincibleTimer = 0.1;
					}
					
					slideAngle = Entity::angleBetweenTwoEntities((*entity), this);
					slideAmount = 300;
				}
			}
		}
	}
}