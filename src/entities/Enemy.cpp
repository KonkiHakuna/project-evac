#include "Enemy.h"
#include "Player.h"
#include <random>
#include <cmath>
#include <stdexcept>

Enemy::Enemy(EnemyType type, sf::Vector2f position)
	: type(type), enemySprite(enemyIdleTexture) {

	initialize(type);

	enemy.setPosition(position);
	enemySprite.setPosition(position);

	// Randomize the preferred avoidance direction.
	static std::mt19937 rng{ std::random_device{}() };

	std::uniform_int_distribution<int> distribution(0, 1);

	avoidanceDirection = distribution(rng) == 0 ? -1 : 1;
}


void Enemy::initialize(EnemyType type) {

	// Each enemy type loads its textures from a separate folder.
	std::string textureFolderPath;


	// Configure gameplay stats and visual size for the selected type.
	switch (type) {

	case EnemyType::NORMAL:
		enemy.setRadius(64);
		enemy.setFillColor(sf::Color::Yellow);
		damage = 15;
		health = 200;
		speed = 2;
		textureFolderPath = "assets/entities/enemy/normal/";
		size = 2.5f;
		break;

	case EnemyType::QUICK:
		enemy.setRadius(48);
		enemy.setFillColor(sf::Color::Blue);
		damage = 10;
		health = 100;
		speed = 5;
		textureFolderPath = "assets/entities/enemy/quick/";
		size = 2.0f;
		break;

	case EnemyType::TANK:
		enemy.setRadius(96);
		enemy.setFillColor(sf::Color(153, 0, 0));
		damage = 50;
		health = 500;
		speed = 1;
		textureFolderPath = "assets/entities/enemy/tank/";
		size = 3.0f;
		break;

	case EnemyType::BOSS:
		enemy.setRadius(128);
		enemy.setFillColor(sf::Color(153, 0, 76));
		damage = 75;
		health = 2000;
		speed = 1;
		textureFolderPath = "assets/entities/enemy/boss/";
		size = 4.0f;
		break;

	default:
		throw std::exception("Invalid type");
	}


	// Center the logical collision shape around its position.
	enemy.setOrigin({ enemy.getRadius(), enemy.getRadius() });


	// Load the animation textures selected for this enemy type.
	if (!enemyIdleTexture.loadFromFile(textureFolderPath + "Warrior_Idle.png")) {
		throw std::exception("Failed to load enemy idle texture");
	}

	if (!enemyRunTexture.loadFromFile(textureFolderPath + "Warrior_Run.png")) {
		throw std::exception("Failed to load enemy run texture");
	}


	// Start with the first frame of the idle animation.
	enemySprite.setTexture(enemyIdleTexture, true);
	enemySprite.setTextureRect({ {0, 0}, {192, 192} });

	// Each frame is 192x192, so the center is 96x96.
	enemySprite.setOrigin({ 96.f, 96.f });

	enemySprite.setScale({ size, size });
}

void Enemy::updateMovementAnimation(sf::Vector2f oldPosition) {

	sf::Vector2f currentPosition = enemy.getPosition();

	// Determine whether the enemy actually moved.
	isMoving = (
		currentPosition.x != oldPosition.x ||
		currentPosition.y != oldPosition.y
		);

	// Prevent rapid sprite flipping during small direction changes.
	float movementX = currentPosition.x - oldPosition.x;

	bool newFacing = movementX > 0.f;

	const float directionThreshold = 0.1f;
	const float directionChangeTime = 0.08f;

	if (std::abs(movementX) < directionThreshold ||
		newFacing == FacingRight) {

		changingFacing = false;
	}

	else if (!changingFacing) {

		changingFacing = true;
		facingClock.restart();
	}

	else if (facingClock.getElapsedTime().asSeconds() >= directionChangeTime) {

		FacingRight = newFacing;
		changingFacing = false;
	}

	enemySprite.setPosition(currentPosition);

	if (FacingRight) {
		enemySprite.setScale({ size, size });
	}

	else {
		enemySprite.setScale({ -size, size });
	}

	updateAnimation();
}


int Enemy::getSpeed() const {
	return speed;
}

void Enemy::updateAnimation() {

	// Change texture only when the enemy switches
	// between moving and standing still.
	if (isMoving != wasMoving) {

		if (isMoving) {
			enemySprite.setTexture(enemyRunTexture, true);
		}

		else {
			enemySprite.setTexture(enemyIdleTexture, true);
		}


		// Restart the new animation from its first frame.
		currentFrame = 0;

		enemySprite.setTextureRect(
			sf::IntRect({ 0, 0 }, { 192, 192 })
		);

		animationClock.restart();

		// Remember the current state so the texture is not reset every frame.
		wasMoving = isMoving;
	}


	// Running and idle animations use different frame counts and speeds.
	int frameCount = isMoving ? 6 : 8;
	float frameTime = isMoving ? 0.10f : 0.12f;


	// Advance the sprite sheet only after enough time has passed.
	if (animationClock.getElapsedTime().asSeconds() >= frameTime) {

		// Modulo wraps the animation back to frame 0
		// after the final frame.
		currentFrame =
			(currentFrame + 1) % frameCount;


		// Each frame occupies a 192x192 section of the texture.
		enemySprite.setTextureRect(
			sf::IntRect(
				{ currentFrame * 192, 0 },
				{ 192, 192 }
			)
		);


		animationClock.restart();
	}
}


int Enemy::getHealth() const {
	return health;
}


void Enemy::takeDamage(int damage) {

	// Negative damage would increase health,
	// so it is treated as an invalid value.
	if (damage < 0) {
		throw std::exception("Damage cannot be negative");
	}


	health -= damage;


	// Keep health from becoming negative.
	if (health < 0) {
		health = 0;
	}
}


void Enemy::draw(sf::RenderWindow& window) const {
	window.draw(enemySprite);
}


bool Enemy::isDead() const {

	if (health == 0) {
		return true;
	}

	else {
		return false;
	}
}


int Enemy::getDamage() const {
	return damage;
}


void Enemy::setPosition(sf::Vector2f position) {

	// Both representations must stay at the same position.
	// Game.cpp can restore this position when enemy movement causes a collision.
	enemy.setPosition(position);
	enemySprite.setPosition(position);
}


sf::Vector2f Enemy::getPosition() const {
	return enemy.getPosition();
}


std::vector<std::unique_ptr<Enemy>> Enemy::createEnemies(int level) {

	// The vector owns all Enemy objects created for this level.
	std::vector<std::unique_ptr<Enemy>>enemies;


	// Index mapping:
	// 0 = normal, 1 = quick, 2 = tank, 3 = boss.
	std::vector<int>numberOfEnemies(4, 0);


	// Determine the number of normal enemies.
	if (level >= 2) {
		numberOfEnemies[0] = 4;
	}

	else {
		numberOfEnemies[0] = 3;
	}


	// Quick enemies start appearing from level 4.
	if (level >= 4) {

		if (numberOfEnemies[1] < 3) {
			numberOfEnemies[1] = level - 3;
		}
	}


	// Tank enemies start appearing from level 7.
	if (level >= 7) {

		if (numberOfEnemies[2] < 3) {
			numberOfEnemies[2] = level - 6;
		}
	}


	// Every tenth level contains a boss instead of regular enemies.
	if (level % 10 == 0) {

		numberOfEnemies[0] = 0;
		numberOfEnemies[1] = 0;
		numberOfEnemies[2] = 0;
		numberOfEnemies[3] = 1;
	}



	// Map indexes to enemy types.
	const EnemyType enemyTypes[] = {
		EnemyType::NORMAL,
		EnemyType::QUICK,
		EnemyType::TANK,
		EnemyType::BOSS
	};

	static std::mt19937 rng{ std::random_device{}() };

	const float spawnWidth = 2880.f;
	const float spawnHeight = 480.f;
	const float gap = 10.f;


	// Create the required number of enemies for each type.
	for (int i = 0; i < numberOfEnemies.size(); i++) {

		for (int j = 0; j < numberOfEnemies[i]; j++) {

			// Create the enemy before selecting its position.
			auto newEnemy = std::make_unique<Enemy>(
				enemyTypes[i],
				sf::Vector2f{ 0.f, 0.f }
			);

			sf::FloatRect bounds = newEnemy->getGlobalBounds();


			// Calculate valid spawn coordinates using the enemy's size.
			int minX = static_cast<int>(std::ceil(
				-bounds.position.x + gap
			));

			int maxX = static_cast<int>(std::floor(
				spawnWidth - bounds.position.x - bounds.size.x - gap
			));

			int minY = static_cast<int>(std::ceil(
				-bounds.position.y + gap
			));

			int maxY = static_cast<int>(std::floor(
				spawnHeight - bounds.position.y - bounds.size.y - gap
			));

			std::uniform_int_distribution<int> randomX(minX, maxX);
			std::uniform_int_distribution<int> randomY(minY, maxY);


			// Check whether the selected spawn position is free.
			auto isFreePosition = [&](sf::Vector2f position) {

				sf::FloatRect spawnBounds = bounds;

				spawnBounds.position += position;

				// Keep a small gap between enemies.
				spawnBounds.position -= sf::Vector2f{ gap, gap };
				spawnBounds.size += sf::Vector2f{ 2.f * gap, 2.f * gap };

				for (const auto& enemy : enemies) {

					if (spawnBounds.findIntersection(
						enemy->getGlobalBounds()
					)) {

						return false;
					}
				}

				return true;
				};


			sf::Vector2f position;
			bool foundPosition = false;


			// Keep a fixed spawn position for the boss.
			if (enemyTypes[i] == EnemyType::BOSS) {

				position = {
					1440.f,
					static_cast<float>(minY)
				};

				foundPosition = isFreePosition(position);
			}


			// Try random positions.
			for (int attempt = 0; attempt < 100 && !foundPosition; attempt++) {

				position = {
					static_cast<float>(randomX(rng)),
					static_cast<float>(randomY(rng))
				};

				if (isFreePosition(position)) {

					foundPosition = true;
				}
			}


			// Search systematically if random attempts failed.
			if (!foundPosition) {

				for (int y = minY; y <= maxY && !foundPosition; y += 8) {

					for (int x = minX; x <= maxX && !foundPosition; x += 8) {

						position = {
							static_cast<float>(x),
							static_cast<float>(y)
						};

						if (isFreePosition(position)) {

							foundPosition = true;
						}
					}
				}
			}


			// Never spawn an enemy inside another enemy.
			if (!foundPosition) {

				throw std::runtime_error("No free enemy spawn position");
			}


			newEnemy->setPosition(position);

			enemies.push_back(std::move(newEnemy));
		}
	}



	// Returning the vector transfers the collection of owned enemies
	// to the caller without manually managing their memory.
	return enemies;
}



sf::FloatRect Enemy::getGlobalBounds() const {

	// Collision calculations use the logical circle bounds,
	// not the animated sprite bounds.
	return enemy.getGlobalBounds();
}


EnemyType Enemy::getType() const {
	return type;
}


bool Enemy::isInAttackRange(const Player& player) const {

	// Expand the enemy's attack area without changing its physical hitbox.
	sf::FloatRect attackBounds = enemy.getGlobalBounds();

	const float attackRange = 10.f;

	attackBounds.position.x -= attackRange;
	attackBounds.position.y -= attackRange;
	attackBounds.size.x += 2.f * attackRange;
	attackBounds.size.y += 2.f * attackRange;

	return attackBounds.findIntersection(
		player.getGlobalBounds()
	).has_value();
}


void Enemy::attack(Player& player) {

	// Damage is applied when the player enters the enemy's attack range
	// and at least one second has passed since the previous attack.
	if (
		isInAttackRange(player)
		&& attackCooldown.getElapsedTime().asSeconds() >= 1
		) {

		// Defence reduces incoming enemy damage.
		if (player.getDefence() == 25) {

			player.takeDamage(
				getDamage() - getDamage() / 4
			);
		}

		else if (player.getDefence() == 50) {

			player.takeDamage(
				getDamage() / 2
			);
		}

		else {

			player.takeDamage(
				getDamage()
			);
		}

		// Start the one-second cooldown after a successful attack.
		attackCooldown.restart();
	}
}


int Enemy::getAvoidanceDirection() const {
	return avoidanceDirection;
}


void Enemy::reverseAvoidanceDirection() {
	avoidanceDirection *= -1;
}


bool Enemy::isAvoidingObstacle() const {
	return avoidingObstacle;
}


void Enemy::setAvoidingObstacle(bool value) {
	avoidingObstacle = value;
}


void Enemy::setAvoidanceTarget(sf::Vector2f position) {
	avoidanceTarget = position;
}


sf::Vector2f Enemy::getAvoidanceTarget() const {
	return avoidanceTarget;
}
