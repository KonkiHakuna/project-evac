
#pragma once

#include <SFML/Graphics.hpp>


// Defines the available enemy variants.
// The selected type determines stats, size and textures.
enum class EnemyType {
	NORMAL,
	QUICK,
	TANK,
	BOSS
};


// Forward declaration is enough here because Player
// is only used as a reference in the class interface.
class Player;


class Enemy {
public:
	Enemy(EnemyType type, sf::Vector2f position);

	// Configures stats, textures and size for the selected enemy type.
	void initialize(EnemyType type);

	// Updates animation based on the actual movement.
	void updateMovementAnimation(sf::Vector2f oldPosition);

	// Returns the movement speed of the enemy.
	int getSpeed() const;

	int getHealth() const;

	// Reduces health by the given amount.
	void takeDamage(int damage);

	void draw(sf::RenderWindow& window) const;

	bool isDead() const;
	int getDamage() const;

	void setPosition(sf::Vector2f position);
	sf::Vector2f getPosition() const;

	// Attempts to damage the player when they are in contact.
	void attack(Player& player);
	bool isInAttackRange(const Player& player) const;

	// Creates all enemies required for the given level.
	// unique_ptr gives the vector ownership of each created Enemy.
	static std::vector<std::unique_ptr<Enemy>> createEnemies(int level);

	sf::FloatRect getGlobalBounds() const;
	EnemyType getType() const;

	// Returns the preferred direction for obstacle avoidance.
	int getAvoidanceDirection() const;

	// Changes the preferred direction for obstacle avoidance.
	void reverseAvoidanceDirection();

	bool isAvoidingObstacle() const;
	void setAvoidingObstacle(bool value);

	// Stores and returns the temporary avoidance target.
	void setAvoidanceTarget(sf::Vector2f position);
	sf::Vector2f getAvoidanceTarget() const;

private:
	// Updates either the idle or running sprite-sheet animation.
	void updateAnimation();

	EnemyType type;

	// Separate clocks are used for attack cooldown and animation timing.
	sf::Clock attackCooldown;
	sf::Clock animationClock;

	int damage;
	int health;
	int speed;

	// Used as the logical position and collision shape.
	sf::CircleShape enemy;

	// Textures and sprite used for the visible enemy animation.
	sf::Texture enemyIdleTexture;
	sf::Texture enemyRunTexture;
	sf::Sprite enemySprite;

	int currentFrame = 0;

	// Tracks transitions between idle and movement animations.
	bool isMoving = false;
	bool wasMoving = false;

	// Controls horizontal sprite orientation.
	bool FacingRight = true;

	// Different enemy types use different visual scales.
	float size = 2.5f;

	// Preferred direction when moving around obstacles.
	// 1 = clockwise, -1 = counterclockwise.
	int avoidanceDirection = 1;

	// Tracks whether the enemy is currently moving around an obstacle.
	bool avoidingObstacle = false;

	// Temporary destination used to move around an obstacle.
	sf::Vector2f avoidanceTarget{ 0.f, 0.f };

	sf::Clock facingClock;
	bool changingFacing = false;
};
