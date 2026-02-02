#include "RoundKing.h"

const string RoundKing::ROUND_KING_ANIM_IDLE = "idle";
const string RoundKing::ROUND_KING_ANIM_CHARGE = "charge";
const string RoundKing::ROUND_KING_ANIM_SHOOT = "shoot";
const string RoundKing::ROUND_KING_ANIM_SLAM = "slam";
const string RoundKing::ROUND_KING_ANIM_JUMP_TELEGRAPH = "jumpTelegraph";
const string RoundKing::ROUND_KING_ANIM_JUMP = "jump";
const string RoundKing::ROUND_KING_ANIM_DIE = "die";


const int RoundKing::ROUND_KING_STATE_IDLE = 1;
const int RoundKing::ROUND_KING_STATE_CHARGE = 2;
const int RoundKing::ROUND_KING_STATE_SHOOT = 3;
const int RoundKing::ROUND_KING_STATE_SLAM = 4;
const int RoundKing::ROUND_KING_STATE_JUMP_TELEGRAPH = 5;
const int RoundKing::ROUND_KING_STATE_JUMP = 6;
const int RoundKing::ROUND_KING_STATE_DEAD = 7;

const int RoundKing::ROUND_KING_PHASE_NORMAL = 1;
const int RoundKing::ROUND_KING_PHASE_DAMAGED = 2;
const int RoundKing::ROUND_KING_PHASE_FRANTIC = 3;

RoundKing::RoundKing(AnimationSet* animSet, AnimationSet* bulletAnimSet){
	this->animSet = animSet;
	this->bulletAnimSet = bulletAnimSet;

	type = "enemy";

	x = Globals::ScreenWidth / 2;
	y = Globals::ScreenHeight / 2;
	moveSpeed = 0;
	moveSpeedMax = 20;
	hp = hpMax = 500;
	damage = 0;
	collisionBoxW = 50;
	collisionBoxH = 30;
	collisionBox.w = collisionBoxW;
	collisionBox.h = collisionBoxH;

	collisionBoxYOffset = -14;

	changeAnimation(ROUND_KING_STATE_IDLE, true);

	updateCollisionBox();
}
void RoundKing::update(){
	
	if (hp < 1 && state != ROUND_KING_STATE_DEAD){
		changeAnimation(ROUND_KING_STATE_DEAD, true);
		moving = false;
		die();
	}

	
	think();

	updateShoot();

	updateCollisionBox();

	updateMovement();

	updateCollisions();

	updateHitBox();
	updateDamages();

	updateAnimation();

	updateInvincibleTimer();
}

void RoundKing::updateShoot(){
	
	if (state == ROUND_KING_STATE_SHOOT){
		shootTimer -= TimeController::timeController.dT;
		shotTimer -= TimeController::timeController.dT;

		
		if (shootTimer <= 0)
		{
			changeAnimation(ROUND_KING_STATE_IDLE, true);
		}
		else if (shotTimer <= 0)
		{
			shotTimer = 0.5;

			Bullet* bullet = new Bullet(bulletAnimSet, x, y);
			SoundManager::soundManager.playSound("shoot");
			bullet->angle = angle;
			Entity::entities.push_back(bullet);
		}
	}
}
void RoundKing::think(){
	
	findNearestTarget();

	
	if (target != NULL){
		
		if (state == ROUND_KING_STATE_IDLE)
			thinkTimer -= TimeController::timeController.dT;

		
		angle = Entity::angleBetweenTwoEntities(this, target);

		
		if (hp > 250)
			aiState = ROUND_KING_PHASE_NORMAL;
		else if (hp > 100)
			aiState = ROUND_KING_PHASE_DAMAGED;
		else
			aiState = ROUND_KING_PHASE_FRANTIC;

		
		if (thinkTimer <= 0 && state == ROUND_KING_STATE_IDLE){
			
			frameTimer = 0;

			
			if (aiState == ROUND_KING_PHASE_NORMAL){
				
				thinkTimer = 2;

				
				int action = getRandomNumber(4);
				if (action % 2 == 0){
					slam();
				}
				else
				{
					charge();
				}
			}
			else if (aiState == ROUND_KING_PHASE_DAMAGED)
			{
				
				thinkTimer = 1.5;

				
				int action = getRandomNumber(6);
				if (action < 2)
					slam();
				else if (action < 4)
					charge();
				else
					jumpTelegraph();
			}
			else 
			{
				
				thinkTimer = 1;

				int action = getRandomNumber(4);
				if (action % 2 == 0)
					jumpTelegraph();
				else
					charge();
			}
		}
	}
	else
	{
		
		moving = 0;
		changeAnimation(ROUND_KING_STATE_IDLE, (state != ROUND_KING_STATE_IDLE));
	}
}
void RoundKing::charge(){
	moving = false;
	SoundManager::soundManager.playSound("laugh");
	changeAnimation(ROUND_KING_STATE_CHARGE, true);
}
void RoundKing::shoot(){
	moving = false;

	
	shootTimer = 5;
	
	shotTimer = 0;
	
	if (aiState != ROUND_KING_PHASE_NORMAL){
		shootTimer = 3;
	}

	changeAnimation(ROUND_KING_STATE_SHOOT, true);
}
void RoundKing::slam(){
	moving = false;
	changeAnimation(ROUND_KING_STATE_SLAM, true);
}
void RoundKing::jumpTelegraph(){
	moving = false;
	frameTimer = 0;
	changeAnimation(ROUND_KING_STATE_JUMP_TELEGRAPH, true);
}
void RoundKing::jump(){
	moving = false;
	frameTimer = 0;
	slideAmount = 100;
	slideAngle = angle;
	changeAnimation(ROUND_KING_STATE_JUMP, true);
}
void RoundKing::die(){
	moving = false;
	changeAnimation(ROUND_KING_STATE_DEAD, true);
	SoundManager::soundManager.playSound("enemyDie");

	roundKingsKilled++;
}
void RoundKing::findNearestTarget(){
	

	target = NULL;
	
	for (auto entity = Entity::entities.begin(); entity != Entity::entities.end(); entity++){
		if ((*entity)->type == "hero" && (*entity)->active){
			
			if (target == NULL){
				target = (LivingEntity*)(*entity); 
			}
			else
			{
				
				if (Entity::distanceBetweenTwoEntities(this, (*entity)) < Entity::distanceBetweenTwoEntities(this, target))
				{
					target = (LivingEntity*)(*entity);
				}
			}
		}
	}
}
void RoundKing::changeAnimation(int newState, bool resetFrameToBeginning){
	state = newState;

	if (state == ROUND_KING_STATE_IDLE)
		currentAnim = animSet->getAnimation(ROUND_KING_ANIM_IDLE);
	if (state == ROUND_KING_STATE_CHARGE)
		currentAnim = animSet->getAnimation(ROUND_KING_ANIM_CHARGE);
	if (state == ROUND_KING_STATE_SHOOT)
		currentAnim = animSet->getAnimation(ROUND_KING_ANIM_SHOOT);
	if (state == ROUND_KING_STATE_SLAM)
		currentAnim = animSet->getAnimation(ROUND_KING_ANIM_SLAM);
	if (state == ROUND_KING_STATE_JUMP_TELEGRAPH)
		currentAnim = animSet->getAnimation(ROUND_KING_ANIM_JUMP_TELEGRAPH);
	if (state == ROUND_KING_STATE_JUMP)
		currentAnim = animSet->getAnimation(ROUND_KING_ANIM_JUMP);
	if (state == ROUND_KING_STATE_DEAD)
		currentAnim = animSet->getAnimation(ROUND_KING_ANIM_DIE);

	if (resetFrameToBeginning)
		currentFrame = currentAnim->getFrame(0);
	else
		currentFrame = currentAnim->getFrame(currentFrame->frameNumber);
}
void RoundKing::updateAnimation(){
	if (currentFrame == NULL || currentAnim == NULL)
		return;

	frameTimer += TimeController::timeController.dT;
	
	if (frameTimer >= currentFrame->duration)
	{
		
		if (currentFrame->frameNumber == currentAnim->getEndFrameNumber()){
			if (state == ROUND_KING_STATE_CHARGE)
				shoot();
			else if (state == ROUND_KING_STATE_JUMP_TELEGRAPH)
				jump();
			else if (state == ROUND_KING_STATE_SLAM || state == ROUND_KING_STATE_JUMP)
				changeAnimation(ROUND_KING_STATE_IDLE, true);
			else if (state == ROUND_KING_STATE_DEAD){
				frameTimer = 0;
				
				if (hp > 0)
					changeAnimation(ROUND_KING_STATE_IDLE, true);
				else
					active = false;
			}
		}
		else 
		{ 
			currentFrame = currentAnim->getNextFrame(currentFrame);

			
			GroupNumber* damages = (GroupNumber*)GroupBuilder::findGroupByName("damage", currentFrame->frameData);
			
			if (damages != NULL && damages->numberOfDataInGroup() > 0)
			{
				
				if (state == ROUND_KING_STATE_SLAM){
					SoundManager::soundManager.playSound("smash");
				}
				else if (state == ROUND_KING_STATE_JUMP)
				{
					SoundManager::soundManager.playSound("crash");
				}
			}

		}
		frameTimer = 0;
	}
}
void RoundKing::updateDamages(){
	
	if (active && hp > 0 && invincibleTimer <= 0){
		for (auto entity = Entity::entities.begin(); entity != Entity::entities.end(); entity++){
			if ((*entity)->active && (*entity)->type == "hero")
			{
				
				LivingEntity* enemy = (LivingEntity*)(*entity);
				
				if (enemy->damage > 0 && Entity::checkCollision(collisionBox, enemy->hitBox)){
					enemy->hitLanded(this);
					hp -= enemy->damage;

					if (hp > 0){
						SoundManager::soundManager.playSound("enemyHit");
						invincibleTimer = 0.1;
					}
				}

			}
		}
	}
}

int RoundKing::roundKingsKilled = 0;