#include "iGraphics.h"
#include <direct.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <windows.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

//::::::::::::::::::::::: Global Variables :::::::::::::::::::::::://

int gameState = 0;
int currentLevel = 1;

// Level transition variables
bool levelTransitioning = false;
int transitionTimer = 0;
int transitionDuration = 180;
bool hasSeenLevel2Loading = false;
bool hasSeenBossLoading = false;

// Backgrounds and Sprites
int loadingBG, menuBG, gameBG, level2BG, level2LoadingBG, bossLoadingBG, bossBG;
int enemySprite;

// Boss Animation Sprites
#define BOSS_WALK_FRAMES 4
#define BOSS_ATTACK_FRAMES 8
#define BOSS_HURT_FRAMES 4
#define BOSS_DEATH_FRAMES 6

int bossWalkSprites[BOSS_WALK_FRAMES];
int bossAttackSprites[BOSS_ATTACK_FRAMES];
int bossHurtSprites[BOSS_HURT_FRAMES];
int bossDeathSprites[BOSS_DEATH_FRAMES];

int bgX1 = 0;
int bgX2 = 1366;
int bgScrollSpeed = 10;

// Ninja
#define RUN_FRAMES 4
int runSprite[RUN_FRAMES];
int runFrame = 0;
int runFrameDelay = 0;
int ninjaX = 300;
int ninjaY = 200;
int ninjaWidth = 128;
int ninjaHeight = 128;

// Jumping
bool isJumping = false;
float jumpVelocity = 0.0f;
float gravity = 2.0f;
float jumpHorizontalSpeed = 5.0f;
const int groundY = 200;

// Double Jump Feature
int jumpCount = 0;
const int maxJumps = 2;
float doubleJumpPower = 18.0f;

// Direction
bool facingRight = true;

// Power Orbs System
#define MAX_ORBS 10
typedef struct {
	int x, y;
	bool active;
	int colorR, colorG, colorB;
} PowerOrb;

PowerOrb orbs[MAX_ORBS];
int score = 0;
int orbSpawnTimer = 0;
int orbSpawnDelay = 120;

// Shooting System
#define MAX_BULLETS 20
#define MAX_BULLET_TRAILS 50
#define MAX_MUZZLE_FLASHES 10
#define MAX_IMPACT_EFFECTS 15

typedef struct {
	int x, y;
	bool active;
	int direction;
	int glowTimer;
	int trailCount;
} Bullet;

typedef struct {
	int x, y;
	bool active;
	int alpha;
	int size;
	int lifetime;
} BulletTrail;

typedef struct {
	int x, y;
	bool active;
	int timer;
	int maxTimer;
	int size;
} MuzzleFlash;

typedef struct {
	int x, y;
	bool active;
	int timer;
	int maxTimer;
	int colorR, colorG, colorB;
	float velocityX, velocityY;
} ImpactEffect;

Bullet bullets[MAX_BULLETS];
BulletTrail bulletTrails[MAX_BULLET_TRAILS];
MuzzleFlash muzzleFlashes[MAX_MUZZLE_FLASHES];
ImpactEffect impactEffects[MAX_IMPACT_EFFECTS];
int bulletSpeed = 15;
int shootCooldown = 0;
int maxShootCooldown = 8;

// Boss Projectiles System
#define MAX_BOSS_PROJECTILES 15
typedef struct {
	int x, y;
	bool active;
	float velocityX, velocityY;
	int glowTimer;
	int size;
	int lifetime;
// Boss Animation States
} BossProjectile;

BossProjectile bossProjectiles[MAX_BOSS_PROJECTILES];

// Enemy System
#define MAX_ENEMIES 8
typedef struct {
	int x, y;
	bool active;
	int width, height;
	int speed;
} Enemy;

Enemy enemies[MAX_ENEMIES];
int enemySpawnTimer = 0;
int enemySpawnDelay = 180;
int enemiesKilled = 0;

typedef enum {
	BOSS_ANIM_WALK,
	BOSS_ANIM_ATTACK,
	BOSS_ANIM_HURT,
	BOSS_ANIM_DEATH
} BossAnimState;

// Boss Fight System
typedef struct {
	int x, y;
	bool active;
	int width, height;
	int health;
	int maxHealth;
	int attackTimer;
	int jumpTimer;
	bool isAttacking;
	bool isJumping;
	float jumpVelocity;
	int attackPattern;
	int moveTimer;
	int moveDirection;
	bool facingLeft;
	int damageFlashTimer;
	int projectileTimer;
	int projectileCooldown;

	// Animation variables
	BossAnimState currentAnimation;
	int animFrame;
	int animTimer;
	int animSpeed;
	bool isDying;
	int deathTimer;
} Boss;

Boss boss;
int ninjaHealth = 5;
int maxNinjaHealth = 5;
int bossAttackCooldown = 0;
int ninjaInvulnerabilityTimer = 0;
bool bossSpawned = false;

// Boss attack types
#define BOSS_ATTACK_CHARGE 0
#define BOSS_ATTACK_JUMP 1
#define BOSS_ATTACK_SLAM 2
#define BOSS_ATTACK_FIRE 3

//::::::::::::::::::::::: Sound System :::::::::::::::::::::::://

// Sound effect flags
bool backgroundMusicPlaying = false;
bool uiMusicPlaying = false;
int currentMusicLevel = 0; // Track which level music is playing

void playGunFireSound() {
	// Try multiple sound file locations and formats
	if (!PlaySound(TEXT("Sounds\\gunfire.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_NOSTOP)) {
		if (!PlaySound(TEXT("gunfire.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_NOSTOP)) {
			if (!PlaySound(TEXT("sounds\\gunfire.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_NOSTOP)) {
				// If no sound file found, play a pleasant beep as fallback
				Beep(1200, 150); // Higher pitched pleasant beep for orb collection
			}
		}
	}
}

void playOrbCollectSound() {
	// Play orb collection sound - short and pleasant
	if (!PlaySound(TEXT("Sounds\\orb_collect.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_NOSTOP)) {
		if (!PlaySound(TEXT("orb_collect.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_NOSTOP)) {
			if (!PlaySound(TEXT("sounds\\orb_collect.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_NOSTOP)) {
				// If no sound file found, play a pleasant beep as fallback
				Beep(1200, 150); // Higher pitched pleasant beep for orb collection
			}
		}
	}
}

void playUIMusic() {
	// Play UI background music - looping
	if (!uiMusicPlaying) {
		bool musicStarted = false;

		if (PlaySound(TEXT("Sounds\\ui_music.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP)) {
			musicStarted = true;
		}
		else if (PlaySound(TEXT("ui_music.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP)) {
			musicStarted = true;
		}
		else if (PlaySound(TEXT("sounds\\ui_music.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP)) {
			musicStarted = true;
		}

		if (musicStarted) {
			uiMusicPlaying = true;
		}
	}
}

void stopUIMusic() {
	if (uiMusicPlaying) {
		PlaySound(NULL, 0, 0);
		uiMusicPlaying = false;
	}
}

void playLevelMusic(int level) {
	// Don't restart music if already playing for this level
	if (backgroundMusicPlaying && currentMusicLevel == level) {
		return;
	}

	// Stop current music first (including UI music)
	PlaySound(NULL, 0, 0);
	backgroundMusicPlaying = false;
	uiMusicPlaying = false;
	currentMusicLevel = 0;

	bool musicStarted = false;

	if (level == 1) {
		// Play Level 1 background music
		if (PlaySound(TEXT("Sounds\\level1_music.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP)) {
			musicStarted = true;
		}
		else if (PlaySound(TEXT("level1_music.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP)) {
			musicStarted = true;
		}
		else if (PlaySound(TEXT("sounds\\level1_music.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP)) {
			musicStarted = true;
		}
	}
	else if (level == 2) {
		// Play Level 2 background music
		if (PlaySound(TEXT("Sounds\\level2_music.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP)) {
			musicStarted = true;
		}
		else if (PlaySound(TEXT("level2_music.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP)) {
			musicStarted = true;
		}
		else if (PlaySound(TEXT("sounds\\level2_music.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP)) {
			musicStarted = true;
		}
	}
	else if (level == 3) {
		// Play Boss fight music
		if (PlaySound(TEXT("Sounds\\boss_music.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP)) {
			musicStarted = true;
		}
		else if (PlaySound(TEXT("boss_music.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP)) {
			musicStarted = true;
		}
		else if (PlaySound(TEXT("sounds\\boss_music.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP)) {
			musicStarted = true;
		}
	}

	if (musicStarted) {
		backgroundMusicPlaying = true;
		currentMusicLevel = level;
	}
}

void playBackgroundMusic() {
	// Legacy function - now calls playLevelMusic for boss fight
	playLevelMusic(3);
}

void stopBackgroundMusic() {
	// Stop all playing sounds
	PlaySound(NULL, 0, 0);
	backgroundMusicPlaying = false;
	uiMusicPlaying = false;
	currentMusicLevel = 0;
}

//::::::::::::::::::::::: Function Declarations :::::::::::::::::::::::://

void createImpactEffect(int x, int y, bool hitEnemy);
void createMuzzleFlash(int x, int y);
void createBulletTrail(int x, int y);
void createBossProjectile(int x, int y, float targetX, float targetY);

bool checkCollision(int x1, int y1, int w1, int h1, int x2, int y2, int radius) {
	int closestX = x2;
	int closestY = y2;

	if (x2 < x1) closestX = x1;
	else if (x2 > x1 + w1) closestX = x1 + w1;

	if (y2 < y1) closestY = y1;
	else if (y2 > y1 + h1) closestY = y1 + h1;

	int dx = x2 - closestX;
	int dy = y2 - closestY;

	return (dx*dx + dy*dy) < (radius * radius);
}

bool checkRectCollision(int x1, int y1, int w1, int h1, int x2, int y2, int w2, int h2) {
	return (x1 < x2 + w2 && x1 + w1 > x2 && y1 < y2 + h2 && y1 + h1 > y2);
}

//::::::::::::::::::::::: Boss Projectile Functions :::::::::::::::::::::::://

void createBossProjectile(int x, int y, float targetX, float targetY) {
	for (int i = 0; i < MAX_BOSS_PROJECTILES; i++) {
		if (!bossProjectiles[i].active) {
			bossProjectiles[i].active = true;
			bossProjectiles[i].x = x;
			bossProjectiles[i].y = y;
			bossProjectiles[i].glowTimer = 0;
			bossProjectiles[i].size = 8 + rand() % 4;
			bossProjectiles[i].lifetime = 300;

			// Calculate velocity towards target
			float dx = targetX - x;
			float dy = targetY - y;
			float distance = sqrt(dx*dx + dy*dy);

			float speed = 8.0f + (rand() % 3);
			bossProjectiles[i].velocityX = (dx / distance) * speed;
			bossProjectiles[i].velocityY = (dy / distance) * speed;
			break;
		}
	}
}

void updateBossProjectiles() {
	for (int i = 0; i < MAX_BOSS_PROJECTILES; i++) {
		if (bossProjectiles[i].active) {
			bossProjectiles[i].x += (int)bossProjectiles[i].velocityX;
			bossProjectiles[i].y += (int)bossProjectiles[i].velocityY;
			bossProjectiles[i].glowTimer++;
			bossProjectiles[i].lifetime--;

			// Create fire trail
			if (bossProjectiles[i].glowTimer % 3 == 0) {
				createImpactEffect(bossProjectiles[i].x + (rand() % 6 - 3),
					bossProjectiles[i].y + (rand() % 6 - 3), true);
			}

			// Check bounds
			if (bossProjectiles[i].x < -20 || bossProjectiles[i].x > 1386 ||
				bossProjectiles[i].y < -20 || bossProjectiles[i].y > 788 ||
				bossProjectiles[i].lifetime <= 0) {
				bossProjectiles[i].active = false;
			}

			// Check collision with ninja
			if (ninjaInvulnerabilityTimer <= 0 &&
				checkCollision(ninjaX, ninjaY, ninjaWidth, ninjaHeight,
				bossProjectiles[i].x, bossProjectiles[i].y, bossProjectiles[i].size)) {

				// Create explosion effect
				for (int j = 0; j < 5; j++) {
					createImpactEffect(bossProjectiles[i].x + (rand() % 20 - 10),
						bossProjectiles[i].y + (rand() % 20 - 10), true);
				}

				bossProjectiles[i].active = false;
				ninjaHealth--;
				ninjaInvulnerabilityTimer = 120;

				if (ninjaHealth <= 0) {
					gameState = 5;
				}
			}
		}
	}
}

void drawBossProjectiles() {
	for (int i = 0; i < MAX_BOSS_PROJECTILES; i++) {
		if (bossProjectiles[i].active) {
			// Outer glow
			int glowSize = bossProjectiles[i].size + (int)(3 * sin(bossProjectiles[i].glowTimer * 0.2));
			iSetColor(255, 100, 0);
			iFilledCircle(bossProjectiles[i].x, bossProjectiles[i].y, glowSize);

			// Inner fire
			iSetColor(255, 200, 50);
			iFilledCircle(bossProjectiles[i].x, bossProjectiles[i].y, bossProjectiles[i].size);

			// Core
			iSetColor(255, 255, 200);
			iFilledCircle(bossProjectiles[i].x, bossProjectiles[i].y, bossProjectiles[i].size / 2);

			// Fire sparks
			iSetColor(255, 150, 0);
			for (int j = 0; j < 4; j++) {
				int sparkX = bossProjectiles[i].x + (rand() % 10 - 5);
				int sparkY = bossProjectiles[i].y + (rand() % 10 - 5);
				iFilledCircle(sparkX, sparkY, 2);
			}
		}
	}
}

void initBossProjectiles() {
	for (int i = 0; i < MAX_BOSS_PROJECTILES; i++) {
		bossProjectiles[i].active = false;
	}
}

//::::::::::::::::::::::: Effect Creation Functions :::::::::::::::::::::::://

void createMuzzleFlash(int x, int y) {
	for (int i = 0; i < MAX_MUZZLE_FLASHES; i++) {
		if (!muzzleFlashes[i].active) {
			muzzleFlashes[i].active = true;
			muzzleFlashes[i].x = x;
			muzzleFlashes[i].y = y;
			muzzleFlashes[i].timer = 0;
			muzzleFlashes[i].maxTimer = 12;
			muzzleFlashes[i].size = 25 + rand() % 15;
			break;
		}
	}
}

void createBulletTrail(int x, int y) {
	for (int i = 0; i < MAX_BULLET_TRAILS; i++) {
		if (!bulletTrails[i].active) {
			bulletTrails[i].active = true;
			bulletTrails[i].x = x + (rand() % 10 - 5);
			bulletTrails[i].y = y + (rand() % 10 - 5);
			bulletTrails[i].alpha = 150 + rand() % 50;
			bulletTrails[i].size = 2 + rand() % 4;
			bulletTrails[i].lifetime = 15 + rand() % 10;
			break;
		}
	}
}

void createImpactEffect(int x, int y, bool hitEnemy) {
	for (int i = 0; i < MAX_IMPACT_EFFECTS; i++) {
		if (!impactEffects[i].active) {
			impactEffects[i].active = true;
			impactEffects[i].x = x;
			impactEffects[i].y = y;
			impactEffects[i].timer = 0;
			impactEffects[i].maxTimer = 20 + rand() % 10;

			if (hitEnemy) {
				impactEffects[i].colorR = 255;
				impactEffects[i].colorG = 50 + rand() % 100;
				impactEffects[i].colorB = 0;
			}
			else {
				impactEffects[i].colorR = 100 + rand() % 50;
				impactEffects[i].colorG = 150 + rand() % 50;
				impactEffects[i].colorB = 255;
			}

			impactEffects[i].velocityX = (rand() % 20 - 10) * 0.5f;
			impactEffects[i].velocityY = (rand() % 20 - 10) * 0.5f;
			break;
		}
	}
}

//::::::::::::::::::::::: Boss Animation Functions :::::::::::::::::::::::://

void setBossAnimation(BossAnimState newAnim) {
	if (boss.currentAnimation != newAnim) {
		boss.currentAnimation = newAnim;
		boss.animFrame = 0;
		boss.animTimer = 0;

		switch (newAnim) {
		case BOSS_ANIM_WALK:
			boss.animSpeed = 8;
			break;
		case BOSS_ANIM_ATTACK:
			boss.animSpeed = 6;
			break;
		case BOSS_ANIM_HURT:
			boss.animSpeed = 4;
			break;
		case BOSS_ANIM_DEATH:
			boss.animSpeed = 10;
			break;
		}
	}
}

void updateBossAnimation() {
	if (!boss.active) return;

	boss.animTimer++;
	if (boss.animTimer >= boss.animSpeed) {
		boss.animTimer = 0;

		switch (boss.currentAnimation) {
		case BOSS_ANIM_WALK:
			boss.animFrame = (boss.animFrame + 1) % BOSS_WALK_FRAMES;
			break;
		case BOSS_ANIM_ATTACK:
			boss.animFrame = (boss.animFrame + 1) % BOSS_ATTACK_FRAMES;
			break;
		case BOSS_ANIM_HURT:
			boss.animFrame = (boss.animFrame + 1) % BOSS_HURT_FRAMES;
			break;
		case BOSS_ANIM_DEATH:
			if (boss.animFrame < BOSS_DEATH_FRAMES - 1) {
				boss.animFrame++;
			}
			break;
		}
	}
}

int getCurrentBossSprite() {
	switch (boss.currentAnimation) {
	case BOSS_ANIM_WALK:
		return bossWalkSprites[boss.animFrame];
	case BOSS_ANIM_ATTACK:
		return bossAttackSprites[boss.animFrame];
	case BOSS_ANIM_HURT:
		return bossHurtSprites[boss.animFrame];
	case BOSS_ANIM_DEATH:
		return bossDeathSprites[boss.animFrame];
	default:
		return bossWalkSprites[0];
	}
}

//::::::::::::::::::::::: Boss Fight Functions :::::::::::::::::::::::://

void initBoss() {
	boss.x = 1000;
	boss.y = groundY - 50;
	boss.width = 200;
	boss.height = 250;
	boss.health = 15; // Increased health for better boss fight
	boss.maxHealth = 15;
	boss.active = false;
	boss.attackTimer = 0;
	boss.jumpTimer = 0;
	boss.isAttacking = false;
	boss.isJumping = false;
	boss.jumpVelocity = 0;
	boss.attackPattern = 0;
	boss.moveTimer = 0;
	boss.moveDirection = -1;
	boss.facingLeft = true;
	boss.damageFlashTimer = 0;
	boss.projectileTimer = 0;
	boss.projectileCooldown = 0;

	// Animation variables
	boss.currentAnimation = BOSS_ANIM_WALK;
	boss.animFrame = 0;
	boss.animTimer = 0;
	boss.animSpeed = 8;
	boss.isDying = false;
	boss.deathTimer = 0;
}

void spawnBoss() {
	if (bossSpawned) return;

	boss.active = true;
	bossSpawned = true;
	setBossAnimation(BOSS_ANIM_WALK);
}

void updateBoss() {
	if (!boss.active || currentLevel != 3) return;

	updateBossAnimation();

	if (boss.isDying) {
		boss.deathTimer++;
		if (boss.deathTimer > 180) { // 3 seconds death animation
			boss.active = false;
		}
		return;
	}

	if (boss.damageFlashTimer > 0) {
		boss.damageFlashTimer--;
		if (boss.damageFlashTimer <= 0) {
			setBossAnimation(BOSS_ANIM_WALK);
		}
	}

	// Projectile cooldown
	if (boss.projectileCooldown > 0) {
		boss.projectileCooldown--;
	}

	boss.moveTimer++;
	if (boss.moveTimer > 120) {
		boss.attackPattern = rand() % 4; // Now includes fire attack
		boss.moveTimer = 0;
		boss.isAttacking = false;
	}

	boss.facingLeft = (boss.x > ninjaX);

	if (boss.attackPattern == BOSS_ATTACK_CHARGE && !boss.isJumping) {
		setBossAnimation(BOSS_ANIM_WALK);
		if (boss.x > ninjaX + 150) {
			boss.x -= 8;
			boss.moveDirection = -1;
		}
		else if (boss.x < ninjaX - 150) {
			boss.x += 8;
			boss.moveDirection = 1;
		}
		else {
			boss.isAttacking = true;
			boss.attackTimer = 30;
			setBossAnimation(BOSS_ANIM_ATTACK);
		}
	}
	else if (boss.attackPattern == BOSS_ATTACK_JUMP) {
		if (!boss.isJumping && boss.jumpTimer <= 0) {
			boss.isJumping = true;
			boss.jumpVelocity = 25.0f;
			boss.jumpTimer = 60;
			setBossAnimation(BOSS_ANIM_ATTACK);
		}
	}
	else if (boss.attackPattern == BOSS_ATTACK_SLAM && !boss.isJumping) {
		boss.isAttacking = true;
		boss.attackTimer = 45;
		setBossAnimation(BOSS_ANIM_ATTACK);
	}
	else if (boss.attackPattern == BOSS_ATTACK_FIRE && boss.projectileCooldown <= 0) {
		setBossAnimation(BOSS_ANIM_ATTACK);
		boss.projectileTimer++;

		if (boss.projectileTimer > 20 && boss.projectileTimer < 60) {
			if (boss.projectileTimer % 8 == 0) { // Fire every 8 frames
				int fireX = boss.x + (boss.facingLeft ? 0 : boss.width);
				int fireY = boss.y + boss.height / 2;
				createBossProjectile(fireX, fireY, ninjaX + ninjaWidth / 2, ninjaY + ninjaHeight / 2);
			}
		}

		if (boss.projectileTimer > 80) {
			boss.projectileTimer = 0;
			boss.projectileCooldown = 90;
			setBossAnimation(BOSS_ANIM_WALK);
		}
	}

	if (boss.isJumping) {
		boss.y += (int)boss.jumpVelocity;
		boss.jumpVelocity -= gravity * 1.5f;

		if (boss.facingLeft && boss.x > ninjaX) {
			boss.x -= 6;
		}
		else if (!boss.facingLeft && boss.x < ninjaX) {
			boss.x += 6;
		}

		if (boss.y <= groundY - 50) {
			boss.y = groundY - 50;
			boss.isJumping = false;
			boss.jumpVelocity = 0;
			setBossAnimation(BOSS_ANIM_WALK);

			if (boss.attackPattern == BOSS_ATTACK_SLAM) {
				if (abs(boss.x - ninjaX) < 200 && ninjaY <= groundY + 50) {
					if (ninjaInvulnerabilityTimer <= 0) {
						ninjaHealth--;
						ninjaInvulnerabilityTimer = 120;
					}
				}
			}
		}
	}

	if (boss.jumpTimer > 0) boss.jumpTimer--;
	if (boss.attackTimer > 0) boss.attackTimer--;

	if (boss.x < 50) boss.x = 50;
	if (boss.x > 1000) boss.x = 1000;
}

void checkBossBulletCollision() {
	if (!boss.active || boss.isDying) return;

	for (int i = 0; i < MAX_BULLETS; i++) {
		if (bullets[i].active) {
			if (checkRectCollision(bullets[i].x - 5, bullets[i].y - 5, 10, 10,
				boss.x, boss.y, boss.width, boss.height)) {

				for (int k = 0; k < 3; k++) {
					createImpactEffect(bullets[i].x + (rand() % 20 - 10),
						bullets[i].y + (rand() % 20 - 10), true);
				}

				bullets[i].active = false;
				boss.health--;
				boss.damageFlashTimer = 15;
				setBossAnimation(BOSS_ANIM_HURT);
				score += 50;

				if (boss.health <= 0) {
					boss.isDying = true;
					boss.deathTimer = 0;
					setBossAnimation(BOSS_ANIM_DEATH);
					score += 1000;
				}
			}
		}
	}
}

void checkBossNinjaCollision() {
	if (!boss.active || boss.isDying || ninjaInvulnerabilityTimer > 0) return;

	if (boss.isAttacking && boss.attackTimer > 0) {
		if (checkRectCollision(ninjaX, ninjaY, ninjaWidth, ninjaHeight,
			boss.x - 50, boss.y, boss.width + 100, boss.height)) {
			ninjaHealth--;
			ninjaInvulnerabilityTimer = 120;

			if (ninjaHealth <= 0) {
				gameState = 5;
			}
		}
	}

	if (!boss.isAttacking && checkRectCollision(ninjaX, ninjaY, ninjaWidth, ninjaHeight,
		boss.x, boss.y, boss.width, boss.height)) {
		ninjaHealth--;
		ninjaInvulnerabilityTimer = 60;

		if (ninjaHealth <= 0) {
			gameState = 5;
		}
	}
}

void drawBoss() {
	if (!boss.active) return;

	// Get current sprite based on animation
	int currentSprite = getCurrentBossSprite();

	// Draw boss sprite (flipped based on direction)
	if (boss.facingLeft) {
		iShowImage(boss.x, boss.y, boss.width, boss.height, currentSprite);
	}
	else {
		iShowImage(boss.x + boss.width, boss.y, -boss.width, boss.height, currentSprite);
	}

	// Boss health bar (only show if not dying)
	if (!boss.isDying) {
		int healthBarWidth = 300;
		int healthBarHeight = 20;
		int healthBarX = (1366 - healthBarWidth) / 2;
		int healthBarY = 700;

		iSetColor(50, 50, 50);
		iFilledRectangle(healthBarX, healthBarY, healthBarWidth, healthBarHeight);

		int currentHealthWidth = (boss.health * healthBarWidth) / boss.maxHealth;
		iSetColor(255, 0, 0);
		iFilledRectangle(healthBarX, healthBarY, currentHealthWidth, healthBarHeight);

		iSetColor(255, 255, 255);
		iRectangle(healthBarX, healthBarY, healthBarWidth, healthBarHeight);

		iSetColor(255, 255, 0);
		iText(healthBarX + healthBarWidth / 2 - 50, healthBarY + 25, "DEMON BOSS", GLUT_BITMAP_TIMES_ROMAN_24);

		char bossHealthText[50];
		sprintf_s(bossHealthText, sizeof(bossHealthText), "%d / %d", boss.health, boss.maxHealth);
		iText(healthBarX + healthBarWidth / 2 - 20, healthBarY + 5, bossHealthText, GLUT_BITMAP_HELVETICA_12);
	}
}

//::::::::::::::::::::::: Bullet System Functions :::::::::::::::::::::::://

void shootBullet() {
	if (shootCooldown > 0) return;

	for (int i = 0; i < MAX_BULLETS; i++) {
		if (!bullets[i].active) {
			bullets[i].active = true;
			bullets[i].x = ninjaX + (facingRight ? ninjaWidth : 0);
			bullets[i].y = ninjaY + ninjaHeight / 2;
			bullets[i].direction = facingRight ? 1 : -1;
			bullets[i].glowTimer = 0;
			bullets[i].trailCount = 0;

			createMuzzleFlash(bullets[i].x, bullets[i].y);
			shootCooldown = maxShootCooldown;

			// Play gun fire sound
			playGunFireSound();
			break;
		}
	}
}

void updateBullets() {
	if (shootCooldown > 0) shootCooldown--;

	for (int i = 0; i < MAX_BULLETS; i++) {
		if (bullets[i].active) {
			bullets[i].x += bulletSpeed * bullets[i].direction;
			bullets[i].glowTimer++;

			if (bullets[i].glowTimer % 2 == 0) {
				createBulletTrail(bullets[i].x, bullets[i].y);
				bullets[i].trailCount++;
			}

			if (bullets[i].x < -10 || bullets[i].x > 1376) {
				if (bullets[i].x > 1376) {
					createImpactEffect(1366, bullets[i].y, false);
				}
				bullets[i].active = false;
			}
		}
	}

	for (int i = 0; i < MAX_BULLET_TRAILS; i++) {
		if (bulletTrails[i].active) {
			bulletTrails[i].lifetime--;
			bulletTrails[i].alpha -= 6;
			bulletTrails[i].size -= 0.1f;

			if (bulletTrails[i].lifetime <= 0 || bulletTrails[i].alpha <= 0) {
				bulletTrails[i].active = false;
			}
		}
	}

	for (int i = 0; i < MAX_MUZZLE_FLASHES; i++) {
		if (muzzleFlashes[i].active) {
			muzzleFlashes[i].timer++;
			if (muzzleFlashes[i].timer >= muzzleFlashes[i].maxTimer) {
				muzzleFlashes[i].active = false;
			}
		}
	}

	for (int i = 0; i < MAX_IMPACT_EFFECTS; i++) {
		if (impactEffects[i].active) {
			impactEffects[i].timer++;
			impactEffects[i].x += (int)impactEffects[i].velocityX;
			impactEffects[i].y += (int)impactEffects[i].velocityY;
			impactEffects[i].velocityY -= 0.2f;

			if (impactEffects[i].timer >= impactEffects[i].maxTimer) {
				impactEffects[i].active = false;
			}
		}
	}
}

void drawBullets() {
	for (int i = 0; i < MAX_BULLET_TRAILS; i++) {
		if (bulletTrails[i].active) {
			int fadeR = (255 * bulletTrails[i].alpha) / 200;
			int fadeG = (255 * bulletTrails[i].alpha) / 200;
			int fadeB = (100 * bulletTrails[i].alpha) / 200;

			iSetColor(fadeR, fadeG, fadeB);
			iFilledCircle(bulletTrails[i].x, bulletTrails[i].y, bulletTrails[i].size);
		}
	}

	for (int i = 0; i < MAX_BULLETS; i++) {
		if (bullets[i].active) {
			int glowSize = 8 + (int)(3 * sin(bullets[i].glowTimer * 0.3));
			iSetColor(255, 200, 0);
			iFilledCircle(bullets[i].x, bullets[i].y, glowSize);

			iSetColor(255, 255, 100);
			iFilledCircle(bullets[i].x, bullets[i].y, 6);

			iSetColor(255, 255, 255);
			iFilledCircle(bullets[i].x, bullets[i].y, 3);

			iSetColor(255, 255, 200);
			for (int j = 1; j <= 3; j++) {
				iFilledCircle(bullets[i].x - (bullets[i].direction * j * 4),
					bullets[i].y, 6 - j);
			}
		}
	}

	for (int i = 0; i < MAX_MUZZLE_FLASHES; i++) {
		if (muzzleFlashes[i].active) {
			float flashIntensity = 1.0f - ((float)muzzleFlashes[i].timer / muzzleFlashes[i].maxTimer);

			iSetColor((int)(255 * flashIntensity), (int)(200 * flashIntensity), 0);
			iFilledCircle(muzzleFlashes[i].x, muzzleFlashes[i].y,
				(int)(muzzleFlashes[i].size * flashIntensity));

			iSetColor((int)(255 * flashIntensity), (int)(255 * flashIntensity),
				(int)(255 * flashIntensity));
			iFilledCircle(muzzleFlashes[i].x, muzzleFlashes[i].y,
				(int)(muzzleFlashes[i].size * flashIntensity * 0.6));

			iSetColor((int)(255 * flashIntensity), (int)(255 * flashIntensity),
				(int)(200 * flashIntensity));
			int rayLength = (int)(20 * flashIntensity);
			iLine(muzzleFlashes[i].x - rayLength, muzzleFlashes[i].y,
				muzzleFlashes[i].x + rayLength, muzzleFlashes[i].y);
			iLine(muzzleFlashes[i].x, muzzleFlashes[i].y - rayLength,
				muzzleFlashes[i].x, muzzleFlashes[i].y + rayLength);
		}
	}

	for (int i = 0; i < MAX_IMPACT_EFFECTS; i++) {
		if (impactEffects[i].active) {
			float effectIntensity = 1.0f - ((float)impactEffects[i].timer / impactEffects[i].maxTimer);

			iSetColor((int)(impactEffects[i].colorR * effectIntensity),
				(int)(impactEffects[i].colorG * effectIntensity),
				(int)(impactEffects[i].colorB * effectIntensity));

			int size = (int)(8 * effectIntensity);
			if (size > 0) {
				iFilledCircle(impactEffects[i].x, impactEffects[i].y, size);

				iLine(impactEffects[i].x - size, impactEffects[i].y,
					impactEffects[i].x + size, impactEffects[i].y);
				iLine(impactEffects[i].x, impactEffects[i].y - size,
					impactEffects[i].x, impactEffects[i].y + size);
			}
		}
	}
}

void initBullets() {
	for (int i = 0; i < MAX_BULLETS; i++) {
		bullets[i].active = false;
		bullets[i].x = 0;
		bullets[i].y = 0;
		bullets[i].direction = 1;
		bullets[i].glowTimer = 0;
		bullets[i].trailCount = 0;
	}

	for (int i = 0; i < MAX_BULLET_TRAILS; i++) {
		bulletTrails[i].active = false;
	}

	for (int i = 0; i < MAX_MUZZLE_FLASHES; i++) {
		muzzleFlashes[i].active = false;
	}

	for (int i = 0; i < MAX_IMPACT_EFFECTS; i++) {
		impactEffects[i].active = false;
	}

	shootCooldown = 0;
}

//::::::::::::::::::::::: Enemy System Functions :::::::::::::::::::::::://

void spawnEnemy() {
	if (currentLevel < 2) return;

	for (int i = 0; i < MAX_ENEMIES; i++) {
		if (!enemies[i].active) {
			enemies[i].active = true;
			enemies[i].x = 1366 + rand() % 100;
			enemies[i].y = groundY - 45;
			enemies[i].speed = 2 + rand() % 3;
			break;
		}
	}
}

void updateEnemies() {
	if (currentLevel < 2) return;

	for (int i = 0; i < MAX_ENEMIES; i++) {
		if (enemies[i].active) {
			enemies[i].x -= enemies[i].speed + bgScrollSpeed / 2;

			if (enemies[i].x < -enemies[i].width) {
				enemies[i].active = false;
			}
		}
	}

	if (currentLevel == 3 && bossSpawned) return;

	enemySpawnTimer++;
	if (enemySpawnTimer >= enemySpawnDelay) {
		spawnEnemy();
		enemySpawnTimer = 0;

		if (enemySpawnDelay > 90) {
			enemySpawnDelay -= 2;
		}
	}
}

void drawEnemies() {
	for (int i = 0; i < MAX_ENEMIES; i++) {
		if (enemies[i].active) {
			iShowImage(enemies[i].x, enemies[i].y, enemies[i].width, enemies[i].height, enemySprite);
		}
	}
}

void checkBulletEnemyCollisions() {
	for (int i = 0; i < MAX_BULLETS; i++) {
		if (bullets[i].active) {
			for (int j = 0; j < MAX_ENEMIES; j++) {
				if (enemies[j].active) {
					if (bullets[i].x >= enemies[j].x &&
						bullets[i].x <= enemies[j].x + enemies[j].width &&
						bullets[i].y >= enemies[j].y &&
						bullets[i].y <= enemies[j].y + enemies[j].height) {

						for (int k = 0; k < 5; k++) {
							createImpactEffect(bullets[i].x + (rand() % 20 - 10),
								bullets[i].y + (rand() % 20 - 10), true);
						}

						bullets[i].active = false;
						enemies[j].active = false;
						score += 20;
						enemiesKilled++;

						if (currentLevel == 2 && enemiesKilled >= 10 && !bossSpawned) {
							levelTransitioning = true;
							transitionTimer = 0;
							hasSeenBossLoading = true;
						}
					}
				}
			}
		}
	}
}

void checkNinjaEnemyCollisions() {
	if (currentLevel < 2 || ninjaInvulnerabilityTimer > 0) return;

	for (int i = 0; i < MAX_ENEMIES; i++) {
		if (enemies[i].active) {
			if (ninjaX < enemies[i].x + enemies[i].width &&
				ninjaX + ninjaWidth > enemies[i].x &&
				ninjaY < enemies[i].y + enemies[i].height &&
				ninjaY + ninjaHeight > enemies[i].y) {

				ninjaHealth--;
				ninjaInvulnerabilityTimer = 60;
				enemies[i].active = false;

				if (ninjaHealth <= 0) {
					gameState = 5;
				}
			}
		}
	}
}

void initEnemies() {
	for (int i = 0; i < MAX_ENEMIES; i++) {
		enemies[i].active = false;
		enemies[i].x = 0;
		enemies[i].y = 0;
		enemies[i].width = 250;
		enemies[i].height = 250;
		enemies[i].speed = 3;
	}
	enemiesKilled = 0;
}

//::::::::::::::::::::::: Orb System Functions :::::::::::::::::::::::://

void initOrbs() {
	srand(time(NULL));
	for (int i = 0; i < MAX_ORBS; i++) {
		orbs[i].active = false;
		orbs[i].x = 0;
		orbs[i].y = 0;
		orbs[i].colorR = 255;
		orbs[i].colorG = 255;
		orbs[i].colorB = 0;
	}
}

void spawnOrb() {
	for (int i = 0; i < MAX_ORBS; i++) {
		if (!orbs[i].active) {
			orbs[i].active = true;
			orbs[i].x = 1366 + rand() % 200;
			orbs[i].y = groundY + 50 + rand() % 300;

			int colorType = rand() % 4;
			switch (colorType) {
			case 0:
				orbs[i].colorR = 255; orbs[i].colorG = 255; orbs[i].colorB = 0;
				break;
			case 1:
				orbs[i].colorR = 0; orbs[i].colorG = 100; orbs[i].colorB = 255;
				break;
			case 2:
				orbs[i].colorR = 255; orbs[i].colorG = 50; orbs[i].colorB = 50;
				break;
			case 3:
				orbs[i].colorR = 50; orbs[i].colorG = 255; orbs[i].colorB = 50;
				break;
			}
			break;
		}
	}
}

void updateOrbs() {
	for (int i = 0; i < MAX_ORBS; i++) {
		if (orbs[i].active) {
			orbs[i].x -= bgScrollSpeed + 3;

			if (orbs[i].x < -50) {
				orbs[i].active = false;
			}
		}
	}

	orbSpawnTimer++;
	if (orbSpawnTimer >= orbSpawnDelay) {
		spawnOrb();
		orbSpawnTimer = 0;

		if (orbSpawnDelay > 60) {
			orbSpawnDelay--;
		}
	}
}

void drawOrbs() {
	for (int i = 0; i < MAX_ORBS; i++) {
		if (orbs[i].active) {
			iSetColor(orbs[i].colorR, orbs[i].colorG, orbs[i].colorB);
			iFilledCircle(orbs[i].x, orbs[i].y, 20);

			iSetColor(255, 255, 255);
			iFilledCircle(orbs[i].x, orbs[i].y, 10);

			iSetColor(orbs[i].colorR / 2, orbs[i].colorG / 2, orbs[i].colorB / 2);
			iCircle(orbs[i].x, orbs[i].y, 25);
		}
	}
}

void checkOrbCollisions() {
	for (int i = 0; i < MAX_ORBS; i++) {
		if (orbs[i].active) {
			if (checkCollision(ninjaX, ninjaY, ninjaWidth, ninjaHeight, orbs[i].x, orbs[i].y, 20)) {
				orbs[i].active = false;
				score += 10;

				// Play orb collection sound
				playOrbCollectSound();
			}
		}
	}
}

//::::::::::::::::::::::: Level Transition Functions :::::::::::::::::::::::://

void startLevelTransition() {
	levelTransitioning = true;
	transitionTimer = 0;

	for (int i = 0; i < MAX_ORBS; i++) {
		orbs[i].active = false;
	}
	for (int i = 0; i < MAX_ENEMIES; i++) {
		enemies[i].active = false;
	}

	if (currentLevel == 1 && score >= 20 && !hasSeenLevel2Loading) {
		hasSeenLevel2Loading = true;
	}
	else if (currentLevel == 2 && enemiesKilled >= 10 && !hasSeenBossLoading) {
		hasSeenBossLoading = true;
	}
}

void updateLevelTransition() {
	if (!levelTransitioning) return;

	transitionTimer++;
	if (transitionTimer >= transitionDuration) {
		levelTransitioning = false;

		if (currentLevel == 1 && hasSeenLevel2Loading && !hasSeenBossLoading) {
			currentLevel = 2;
			ninjaHealth = maxNinjaHealth;

			// Start Level 2 music
			playLevelMusic(2);
		}
		else if (currentLevel == 2 && hasSeenBossLoading) {
			currentLevel = 3;

			ninjaX = 300;
			ninjaY = groundY;
			isJumping = false;
			jumpVelocity = 0;
			jumpCount = 0;
			ninjaHealth = maxNinjaHealth;
			ninjaInvulnerabilityTimer = 0;

			initBoss();
			initBossProjectiles();
			spawnBoss();

			// Start boss battle music
			playLevelMusic(3);
		}

		transitionTimer = 0;
	}
}

//::::::::::::::::::::::: Load Assets :::::::::::::::::::::::://

void loadAssets() {
	loadingBG = iLoadImage("Images//loading_bg.png");
	menuBG = iLoadImage("Images//menu_bg.png");
	gameBG = iLoadImage("Images//game_bg.png");
	level2BG = iLoadImage("Images//level2_bg.png");
	level2LoadingBG = iLoadImage("Images//level2_loading.png");
	bossLoadingBG = iLoadImage("Images//boss_loading.png");
	bossBG = iLoadImage("Images//boss_bg.png");

	enemySprite = iLoadImage("Images//enemy.png");

	// Load boss animation sprites
	// Walk animation
	bossWalkSprites[0] = iLoadImage("Images//boss_walk_1.png");
	bossWalkSprites[1] = iLoadImage("Images//boss_walk_2.png");
	bossWalkSprites[2] = iLoadImage("Images//boss_walk_3.png");
	bossWalkSprites[3] = iLoadImage("Images//boss_walk_4.png");

	// Attack animation
	bossAttackSprites[0] = iLoadImage("Images//boss_attack_1.png");
	bossAttackSprites[1] = iLoadImage("Images//boss_attack_2.png");
	bossAttackSprites[2] = iLoadImage("Images//boss_attack_3.png");
	bossAttackSprites[3] = iLoadImage("Images//boss_attack_4.png");
	bossAttackSprites[4] = iLoadImage("Images//boss_attack_5.png");
	bossAttackSprites[5] = iLoadImage("Images//boss_attack_6.png");
	bossAttackSprites[6] = iLoadImage("Images//boss_attack_7.png");
	bossAttackSprites[7] = iLoadImage("Images//boss_attack_8.png");

	// Hurt animation
	bossHurtSprites[0] = iLoadImage("Images//boss_hurt_1.png");
	bossHurtSprites[1] = iLoadImage("Images//boss_hurt_2.png");
	bossHurtSprites[2] = iLoadImage("Images//boss_hurt_3.png");
	bossHurtSprites[3] = iLoadImage("Images//boss_hurt_4.png");

	// Death animation
	bossDeathSprites[0] = iLoadImage("Images//boss_death_1.png");
	bossDeathSprites[1] = iLoadImage("Images//boss_death_2.png");
	bossDeathSprites[2] = iLoadImage("Images//boss_death_3.png");
	bossDeathSprites[3] = iLoadImage("Images//boss_death_4.png");
	bossDeathSprites[4] = iLoadImage("Images//boss_death_5.png");
	bossDeathSprites[5] = iLoadImage("Images//boss_death_6.png");

	runSprite[0] = iLoadImage("Images//ninjaa_1.png");
	runSprite[1] = iLoadImage("Images//ninjaa_2.png");
	runSprite[2] = iLoadImage("Images//ninjaa_3.png");
	runSprite[3] = iLoadImage("Images//ninjaa_4.png");

	initOrbs();
	initBullets();
	initEnemies();
	initBoss();
	initBossProjectiles();
}

//::::::::::::::::::::::: Drawing :::::::::::::::::::::::://

void iDraw() {
	iClear();

	if (gameState == 0) {
		iShowImage(0, 0, 1366, 768, loadingBG);
		iSetColor(0, 0, 0);
		iFilledRectangle(533, 100, 300, 60);
		iSetColor(255, 255, 255);
		iText(593, 125, "Tap to Continue", GLUT_BITMAP_TIMES_ROMAN_24);

		// Start UI music on loading screen
		playUIMusic();
	}
	else if (gameState == 1) {
		iShowImage(0, 0, 1366, 768, menuBG);

		iSetColor(0, 0, 0);
		iFilledRectangle(50, 520, 300, 60);
		iFilledRectangle(50, 430, 300, 60);
		iFilledRectangle(50, 340, 300, 60);
		iFilledRectangle(50, 250, 300, 60);

		iSetColor(255, 255, 255);
		iRectangle(50, 520, 300, 60);
		iRectangle(50, 430, 300, 60);
		iRectangle(50, 340, 300, 60);
		iRectangle(50, 250, 300, 60);

		iText(140, 540, "Start", GLUT_BITMAP_TIMES_ROMAN_24);
		iText(110, 450, "Instructions", GLUT_BITMAP_TIMES_ROMAN_24);
		iText(120, 360, "About Us", GLUT_BITMAP_TIMES_ROMAN_24);
		iText(155, 270, "Exit", GLUT_BITMAP_TIMES_ROMAN_24);

		// Continue playing UI music in main menu
		playUIMusic();
	}
	else if (gameState == 2) {
		iClear();
		iSetColor(255, 255, 255);
		iText(500, 600, "INSTRUCTIONS", GLUT_BITMAP_TIMES_ROMAN_24);
		iText(400, 500, "Use ARROW KEYS to move the ninja", GLUT_BITMAP_HELVETICA_18);
		iText(400, 470, "UP ARROW: Jump (press twice for double jump!)", GLUT_BITMAP_HELVETICA_18);
		iText(400, 440, "LEFT/RIGHT ARROWS: Move", GLUT_BITMAP_HELVETICA_18);
		iText(400, 410, "SPACEBAR: Shoot (Level 2+ only)", GLUT_BITMAP_HELVETICA_18);
		iText(400, 380, "Collect colorful power orbs to increase your score!", GLUT_BITMAP_HELVETICA_18);
		iText(400, 350, "Level 2 unlocks at 20 points with enemies!", GLUT_BITMAP_HELVETICA_18);
		iText(400, 320, "Boss Fight unlocks after killing 3 enemies!", GLUT_BITMAP_HELVETICA_18);
		iText(400, 290, "Survive the boss fight - you have 5 lives!", GLUT_BITMAP_HELVETICA_18);
		iText(500, 160, "Click anywhere to return to menu", GLUT_BITMAP_HELVETICA_18);


		// Continue playing UI music in instructions
		playUIMusic();
	}
	else if (gameState == 3) {
		iClear();
		iSetColor(255, 255, 255);
		iText(550, 600, "ABOUT US", GLUT_BITMAP_TIMES_ROMAN_24);

		iText(450, 470, "Sadia Afrin Tisha -00724105101034", GLUT_BITMAP_HELVETICA_18);
		iText(450, 440, "Sara Shawlin      -00724105101041", GLUT_BITMAP_HELVETICA_18);
		iText(450, 410, "Abdullah Al Shafi-00724105101042", GLUT_BITMAP_HELVETICA_18);
		iText(500, 280, "Click anywhere to return to menu", GLUT_BITMAP_HELVETICA_18);

		// Continue playing UI music in about screen
		playUIMusic();
	}
	else if (gameState == 4) {
		if (score >= 20 && currentLevel == 1 && !hasSeenLevel2Loading && !levelTransitioning) {
			startLevelTransition();
		}
		else if (enemiesKilled >= 10 && currentLevel == 2 && !hasSeenBossLoading && !levelTransitioning) {
			startLevelTransition();
		}

		if (levelTransitioning) {
			iSetColor(0, 0, 0);
			iFilledRectangle(0, 0, 1366, 768);

			char* levelText = "Loading Level 2...";
			char* subText = "Get ready for enemy combat!";

			if (currentLevel == 2 && hasSeenBossLoading) {
				levelText = "Loading Boss Fight...";
				subText = "Face the Animated Demon Boss with Fire Attacks!";
			}

			int progressWidth = (int)((float)transitionTimer / transitionDuration * 400);
			iSetColor(50, 50, 50);
			iFilledRectangle(483, 200, 400, 30);
			iSetColor(255, 255, 255);
			iRectangle(483, 200, 400, 30);
			iSetColor(255, 100, 100);
			iFilledRectangle(485, 202, progressWidth - 4, 26);

			iSetColor(255, 255, 255);
			iText(600, 250, levelText, GLUT_BITMAP_TIMES_ROMAN_24);
			iText(450, 150, subText, GLUT_BITMAP_HELVETICA_18);

			int progressPercent = (int)((float)transitionTimer / transitionDuration * 100);
			char progressText[20];
			sprintf_s(progressText, sizeof(progressText), "%d%%", progressPercent);
			iText(675, 210, progressText, GLUT_BITMAP_HELVETICA_12);

			return;
		}

		if (currentLevel == 3) {
			iShowImage(0, 0, 1366, 768, bossBG);
		}
		else {
			int currentBG = (currentLevel == 2) ? level2BG : gameBG;
			iShowImage(bgX1, 0, 1366, 768, currentBG);
			iShowImage(bgX2, 0, 1366, 768, currentBG);
		}

		if (currentLevel == 1) {
			drawOrbs();
		}
		else if (currentLevel == 2) {
			drawEnemies();
		}
		else if (currentLevel == 3) {
			drawBoss();
			drawBossProjectiles();
		}

		drawBullets();

		if (ninjaInvulnerabilityTimer > 0 && ninjaInvulnerabilityTimer % 8 < 4) {
			// Flash effect
		}
		else {
			if (facingRight) {
				iShowImage(ninjaX, ninjaY, ninjaWidth, ninjaHeight, runSprite[runFrame]);
			}
			else {
				iShowImage(ninjaX + ninjaWidth, ninjaY, -ninjaWidth, ninjaHeight, runSprite[runFrame]);
			}
		}

		iSetColor(0, 0, 0);
		iFilledRectangle(20, 700, 350, 50);
		iSetColor(255, 255, 255);
		iRectangle(20, 700, 350, 50);

		char scoreText[100];
		if (currentLevel == 3) {
			sprintf_s(scoreText, sizeof(scoreText), "Score: %d | Level: BOSS FIGHT", score);
		}
		else {
			sprintf_s(scoreText, sizeof(scoreText), "Score: %d | Level: %d", score, currentLevel);
		}
		iText(30, 720, scoreText, GLUT_BITMAP_TIMES_ROMAN_24);

		iSetColor(255, 0, 0);
		iText(30, 650, "Ninja Health:", GLUT_BITMAP_HELVETICA_18);
		for (int i = 0; i < maxNinjaHealth; i++) {
			if (i < ninjaHealth) {
				iSetColor(255, 0, 0);
			}
			else {
				iSetColor(100, 100, 100);
			}
			iFilledCircle(150 + i * 25, 655, 8);
		}

		if (currentLevel == 1) {
			iSetColor(255, 255, 0);
			iFilledCircle(280, 725, 10);
			iSetColor(255, 255, 255);
			iFilledCircle(280, 725, 5);

			char orbText[20];
			sprintf_s(orbText, sizeof(orbText), "x %d", score / 10);
			iText(300, 718, orbText, GLUT_BITMAP_HELVETICA_18);

			if (score >= 15 && score < 20) {
				iSetColor(255, 255, 0);
				iText(500, 400, "Level 2 approaching! Get ready for enemies!", GLUT_BITMAP_TIMES_ROMAN_24);
			}
		}
		else if (currentLevel == 2) {
			iSetColor(255, 100, 100);
			iText(30, 620, "LEVEL 2: Press SPACEBAR to shoot enemies!", GLUT_BITMAP_HELVETICA_18);

			iSetColor(255, 255, 0);
			char enemyText[50];
			sprintf_s(enemyText, sizeof(enemyText), "Enemies Killed: %d/10", enemiesKilled);
			iText(30, 590, enemyText, GLUT_BITMAP_HELVETICA_18);

			if (shootCooldown > 0) {
				iSetColor(255, 200, 0);
				iFilledRectangle(30, 560, (shootCooldown * 15), 8);
				iSetColor(255, 255, 255);
				iRectangle(30, 560, (maxShootCooldown * 15), 8);
				iText(30, 540, "Reloading...", GLUT_BITMAP_HELVETICA_12);
			}
			else {
				iSetColor(0, 255, 0);
				iFilledRectangle(30, 560, (maxShootCooldown * 15), 8);
				iSetColor(255, 255, 255);
				iRectangle(30, 560, (maxShootCooldown * 15), 8);
				iText(30, 540, "Ready to Fire!", GLUT_BITMAP_HELVETICA_12);
			}

			if (enemiesKilled >= 8 && enemiesKilled < 10) {
				iSetColor(255, 255, 0);
				iText(450, 400, "Boss Fight approaching! Get ready!", GLUT_BITMAP_TIMES_ROMAN_24);
			}
		}
		else if (currentLevel == 3) {
			iSetColor(255, 100, 100);
			iText(30, 620, "BOSS FIGHT: Jump to avoid fire! Shoot to damage!", GLUT_BITMAP_HELVETICA_18);

			iSetColor(255, 255, 0);
			iText(30, 590, "Boss fires projectiles and has multiple attack patterns!", GLUT_BITMAP_HELVETICA_18);

			if (ninjaInvulnerabilityTimer > 0) {
				iSetColor(255, 255, 0);
				char invulnText[30];
				sprintf_s(invulnText, sizeof(invulnText), "Invulnerable: %.1f", ninjaInvulnerabilityTimer / 60.0f);
				iText(30, 560, invulnText, GLUT_BITMAP_HELVETICA_18);
			}

			// Show boss current action
			if (boss.active && !boss.isDying) {
				iSetColor(255, 200, 100);
				char* bossAction = "Walking";
				if (boss.currentAnimation == BOSS_ANIM_ATTACK) {
					if (boss.attackPattern == BOSS_ATTACK_FIRE) {
						bossAction = "FIRING!";
					}
					else if (boss.attackPattern == BOSS_ATTACK_SLAM) {
						bossAction = "SLAM ATTACK!";
					}
					else if (boss.attackPattern == BOSS_ATTACK_CHARGE) {
						bossAction = "CHARGING!";
					}
					else {
						bossAction = "JUMP ATTACK!";
					}
				}
				else if (boss.currentAnimation == BOSS_ANIM_HURT) {
					bossAction = "Hurt";
				}

				char bossStatusText[50];
				sprintf_s(bossStatusText, sizeof(bossStatusText), "Boss: %s", bossAction);
				iText(1000, 620, bossStatusText, GLUT_BITMAP_HELVETICA_18);
			}
		}

		iSetColor(255, 255, 255);
		char jumpText[30];
		if (isJumping) {
			sprintf_s(jumpText, sizeof(jumpText), "Jumps: %d/%d", jumpCount, maxJumps);
		}
		else {
			sprintf_s(jumpText, sizeof(jumpText), "Jumps: Ready");
		}
		iText(1200, 720, jumpText, GLUT_BITMAP_HELVETICA_18);

		if (isJumping && jumpCount < maxJumps) {
			iSetColor(255, 255, 255);
			iText(ninjaX - 20, ninjaY + ninjaHeight + 10, "Double Jump!", GLUT_BITMAP_HELVETICA_12);
		}
	}
	else if (gameState == 5) {
		iClear();
		iSetColor(255, 0, 0);
		iText(550, 450, "GAME OVER!", GLUT_BITMAP_TIMES_ROMAN_24);
		iSetColor(255, 255, 255);
		char finalScore[50];
		sprintf_s(finalScore, sizeof(finalScore), "Final Score: %d", score);
		iText(550, 400, finalScore, GLUT_BITMAP_TIMES_ROMAN_24);

		char* deathMessage = "You were defeated! Better luck next time!";
		if (currentLevel == 3) {
			if (boss.active || !boss.isDying) {
				deathMessage = "The Animated Demon Boss defeated you! Train harder!";
			}
			else {
				deathMessage = "Congratulations! You defeated the animated boss!";
				iSetColor(0, 255, 0);
				iText(500, 500, "VICTORY!", GLUT_BITMAP_TIMES_ROMAN_24);
				iSetColor(255, 255, 255);
			}
		}
		else if (currentLevel == 2) {
			char enemyKillText[50];
			sprintf_s(enemyKillText, sizeof(enemyKillText), "Enemies Killed: %d", enemiesKilled);
			iText(550, 320, enemyKillText, GLUT_BITMAP_TIMES_ROMAN_24);
		}

		iText(400, 300, deathMessage, GLUT_BITMAP_HELVETICA_18);
		iText(500, 250, "Press R to restart or click to return to menu", GLUT_BITMAP_HELVETICA_18);

		// Stop background music on game over
		stopBackgroundMusic();
	}
}

//::::::::::::::::::::::: Game Update :::::::::::::::::::::::://

void gameUpdate() {
	if (gameState != 4) return;

	updateLevelTransition();

	if (levelTransitioning) return;

	if (ninjaInvulnerabilityTimer > 0) {
		ninjaInvulnerabilityTimer--;
	}

	if (currentLevel == 1) {
		updateOrbs();
		checkOrbCollisions();
	}
	else if (currentLevel == 2) {
		updateEnemies();
		checkBulletEnemyCollisions();
		checkNinjaEnemyCollisions();
	}
	else if (currentLevel == 3) {
		updateBoss();
		updateBossProjectiles();
		checkBossBulletCollision();
		checkBossNinjaCollision();

		if (!boss.active && bossSpawned && boss.deathTimer > 180) {
			gameState = 5;
		}
	}

	updateBullets();

	if (isJumping) {
		ninjaY += (int)jumpVelocity;
		jumpVelocity -= gravity;

		if (facingRight) {
			if (ninjaX < 600 || currentLevel == 3) ninjaX += (int)jumpHorizontalSpeed;
			else {
				bgX1 -= bgScrollSpeed;
				bgX2 -= bgScrollSpeed;
			}
		}
		else {
			if (ninjaX > 300 || currentLevel == 3) ninjaX -= (int)jumpHorizontalSpeed;
			else {
				bgX1 += bgScrollSpeed;
				bgX2 += bgScrollSpeed;
			}
		}

		if (ninjaY <= groundY) {
			ninjaY = groundY;
			isJumping = false;
			jumpVelocity = 0;
			jumpCount = 0;
		}
	}

	if (currentLevel != 3) {
		if (bgX1 <= -1366) bgX1 = bgX2 + 1366;
		if (bgX2 <= -1366) bgX2 = bgX1 + 1366;
		if (bgX1 >= 1366)  bgX1 = bgX2 - 1366;
		if (bgX2 >= 1366)  bgX2 = bgX1 - 1366;
	}
}

//::::::::::::::::::::::: Keyboard :::::::::::::::::::::::://

void iKeyboard(unsigned char key) {
	if (key == ' ' && currentLevel >= 2 && !levelTransitioning) {
		shootBullet();
	}

	if (key == 'r' || key == 'R') {
		if (gameState == 4 || gameState == 5) {
			// Stop any background music
			stopBackgroundMusic();

			score = 0;
			currentLevel = 1;
			levelTransitioning = false;
			transitionTimer = 0;
			hasSeenLevel2Loading = false;
			hasSeenBossLoading = false;
			shootCooldown = 0;
			ninjaHealth = maxNinjaHealth;
			ninjaInvulnerabilityTimer = 0;
			bossSpawned = false;

			initOrbs();
			initBullets();
			initEnemies();
			initBoss();
			initBossProjectiles();

			orbSpawnTimer = 0;
			orbSpawnDelay = 120;
			enemySpawnTimer = 0;
			enemySpawnDelay = 180;

			ninjaX = 300;
			ninjaY = groundY;
			isJumping = false;
			jumpVelocity = 0;
			jumpCount = 0;
			facingRight = true;

			gameState = 4;

			// Start Level 1 music
			playLevelMusic(1);
		}
	}
}

void iSpecialKeyboard(unsigned char key) {
	if (gameState != 4 || levelTransitioning) return;

	if (key == GLUT_KEY_UP) {
		if (jumpCount == 0) {
			isJumping = true;
			jumpVelocity = 20.0f;
			jumpCount = 1;
		}
		else if (jumpCount == 1 && isJumping) {
			jumpVelocity = doubleJumpPower;
			jumpCount = 2;
		}
		return;
	}

	if (isJumping && currentLevel != 3) return;

	if (key == GLUT_KEY_RIGHT) {
		facingRight = true;

		if (currentLevel == 3) {
			if (ninjaX < 1200) ninjaX += 12;
		}
		else {
			if (ninjaX < 600) ninjaX += 10;
			else {
				bgX1 -= bgScrollSpeed;
				bgX2 -= bgScrollSpeed;
			}
		}

		runFrameDelay++;
		if (runFrameDelay >= 3) {
			runFrame = (runFrame + 1) % RUN_FRAMES;
			runFrameDelay = 0;
		}
	}
	else if (key == GLUT_KEY_LEFT) {
		facingRight = false;

		if (currentLevel == 3) {
			if (ninjaX > 50) ninjaX -= 12;
		}
		else {
			if (ninjaX > 300) ninjaX -= 10;
			else {
				bgX1 += bgScrollSpeed;
				bgX2 += bgScrollSpeed;
			}
		}

		runFrameDelay++;
		if (runFrameDelay >= 3) {
			runFrame = (runFrame + 1) % RUN_FRAMES;
			runFrameDelay = 0;
		}
	}
}

//::::::::::::::::::::::: Mouse :::::::::::::::::::::::://

void iMouse(int button, int state, int mx, int my) {
	if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
		if (gameState == 0) {
			if (mx >= 533 && mx <= 833 && my >= 100 && my <= 160) {
				gameState = 1;
			}
		}
		else if (gameState == 1) {
			if (mx >= 50 && mx <= 350) {
				if (my >= 520 && my <= 580) {
					gameState = 4;
					score = 0;
					currentLevel = 1;
					levelTransitioning = false;
					transitionTimer = 0;
					hasSeenLevel2Loading = false;
					hasSeenBossLoading = false;
					ninjaHealth = maxNinjaHealth;
					ninjaInvulnerabilityTimer = 0;
					bossSpawned = false;

					initOrbs();
					initBullets();
					initEnemies();
					initBoss();
					initBossProjectiles();

					orbSpawnTimer = 0;
					orbSpawnDelay = 120;
					enemySpawnTimer = 0;
					enemySpawnDelay = 180;

					ninjaX = 300;
					ninjaY = groundY;
					isJumping = false;
					jumpVelocity = 0;
					jumpCount = 0;
					facingRight = true;

					// Start Level 1 music
					playLevelMusic(1);
				}
				else if (my >= 430 && my <= 490) gameState = 2;
				else if (my >= 340 && my <= 400) gameState = 3;
				else if (my >= 250 && my <= 310) exit(0);
			}
		}
		else if (gameState == 2 || gameState == 3) {
			gameState = 1;
		}
		else if (gameState == 5) {
			gameState = 1;
			// Stop background music and start UI music when returning to menu
			stopBackgroundMusic();
			playUIMusic();
		}
	}
}

void iMouseMove(int mx, int my) { }
void iPassiveMouseMove(int mx, int my) { }

//::::::::::::::::::::::: Main :::::::::::::::::::::::://

int main() {
	iInitialize(1366, 768, "Games of Honour");
	loadAssets();
	iSetTimer(20, gameUpdate);
	iStart();
	return 0;
}