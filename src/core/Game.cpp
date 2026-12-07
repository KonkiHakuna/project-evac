
#include "Game.h"

#include "world/Lobby.h"
#include "ui/StartScreen.h"
#include "ui/PauseMenu.h"
#include "ui/hud.h"
#include "ui/InventoryUI.h"
#include <algorithm>
#include <random>
#include <cmath>
#include <limits>

Game::Game() : window(sf::VideoMode(sf::Vector2u{ 2880,1920 }), "Evac", sf::Style::Default, sf::State::Fullscreen) {

	// Seed rand() using the current time so random results
	// are different between game launches.
	srand(time(nullptr));

	// Limit the maximum number of frames per second to 240.
	window.setFramerateLimit(240);
}
void Game::run() {

	// Create a clock to measure the time between frames.
	sf::Clock frameClock;

	while (window.isOpen()) {

		// Get the time elapsed since the last frame and restart the clock.
		// It is used for frame-rate independent projectile movement.
		float deltaTime = frameClock.restart().asSeconds();



		// =========================
		// Event handling
		// =========================

		while (auto const event = window.pollEvent()) {
			if (event->is<sf::Event::Closed>()) {
				window.close();
			}

			// Start screen input.
			if (currentGameState == GameState::startScreen) {

				if (event->is<sf::Event::KeyPressed>()) {

					// Start the game and enter the lobby.
					if (event->getIf<sf::Event::KeyPressed>()->scancode == sf::Keyboard::Scancode::Space) {
						currentGameState = GameState::lobby;
					}
				}
			}
			else {

				// Toggle pause with Escape.
				if (event->is<sf::Event::KeyPressed>()) {

					if (event->getIf<sf::Event::KeyPressed>()->scancode == sf::Keyboard::Scancode::Escape) {

						if (currentGameState != GameState::paused) {

							// Remember where the player was before opening the pause menu.
							previousGameState = currentGameState;
							currentGameState = GameState::paused;
						}
						else {

							// Return to the state that was active before pausing.
							currentGameState = previousGameState;
						}
					}
				}



				// =========================
				// Pause menu input
				// =========================

				if (currentGameState == GameState::paused) {

					if (event->is<sf::Event::MouseMoved>()) {
						pauseMenu.mouseMove(*event->getIf<sf::Event::MouseMoved>());
					}


					if (event->is<sf::Event::MouseButtonPressed>()) {
						pauseMenu.mouseClick(*event->getIf<sf::Event::MouseButtonPressed>());

						// Decision 0 resumes the previous game state.
						if (pauseMenu.getDecision() == 0) {
							currentGameState = previousGameState;
						}

						// Decision 1 closes the game.
						else if (pauseMenu.getDecision() == 1) {
							window.close();
						}

						// Clear the decision after handling the click.
						pauseMenu.resetDecision();
					}

					// Save and load shortcuts available while paused.
					if (event->is<sf::Event::KeyPressed>()) {

						if (event->getIf<sf::Event::KeyPressed>()->scancode == sf::Keyboard::Scancode::K) {
							save.SaveGame(player, inventory);
						}

						if (event->getIf<sf::Event::KeyPressed>()->scancode == sf::Keyboard::Scancode::L) {
							save.LoadGame(player, inventory);
						}
					}
				}



				// =========================
				// Lobby input
				// =========================

				if (currentGameState == GameState::lobby) {

					// Enter the cave when the player is standing
					// inside the cave entrance and presses E.
					if (lobby.playerLocation(player) == LobbyLocation::caveEntrance) {

						if (event->is<sf::Event::KeyPressed>()) {

							if (event->getIf<sf::Event::KeyPressed>()->scancode == sf::Keyboard::Scancode::E) {
								currentGameState = GameState::cave;
								player.resetPosition(window);

								// Reset the cave back to its first wave.
								cave.clear();

								// Remove projectiles left from the previous cave session.
								projectiles.clear();
							}
						}
					}

					// Handle interaction with the other lobby locations.
					else {

						if (lobby.playerLocation(player) != LobbyLocation::Default) {

							// Open the shop with E.
							if (!shop.getShoppingStatus()) {

								if (event->is<sf::Event::KeyPressed>()) {

									if (event->getIf<sf::Event::KeyPressed>()->scancode == sf::Keyboard::Scancode::E) {

										// Hide inventory so the shop and inventory
										// are not open at the same time.
										inventoryUI.setInventoryStatus(false);
										shop.setShoppingStatus(true);

										// Remember which shop the player is currently using.
										shop.setCurrentShopLocation(lobby.playerLocation(player));
									}
								}
							}

							// Shop mouse input while the shop is open.
							else {

								if (event->is<sf::Event::MouseMoved>()) {
									shop.mouseMove(*event->getIf<sf::Event::MouseMoved>());
								}

								if (event->is<sf::Event::MouseButtonPressed>()) {

									if (event->getIf<sf::Event::MouseButtonPressed>()->button == sf::Mouse::Button::Left) {
										shop.mouseClick(*event->getIf<sf::Event::MouseButtonPressed>(), inventory);
									}
								}
							}
						}
					}

					// Toggle inventory with Tab when the shop is closed.
					if (!shop.getShoppingStatus()) {

						if (event->is<sf::Event::KeyPressed>()) {

							if (event->getIf<sf::Event::KeyPressed>()->scancode == sf::Keyboard::Scancode::Tab) {

								if (inventoryUI.getInventoryStatus()) {
									inventoryUI.setInventoryStatus(false);

									// Close the item action menu when the inventory is closed.
									inventoryItemOptions.setChoosingStatus(false);
									inventoryItemOptions.setSelectedItem(nullptr);
								}

								else {
									inventoryUI.setInventoryStatus(true);
								}
							}
						}
					}

					// Inventory mouse input.
					if (inventoryUI.getInventoryStatus()) {

						if (event->is<sf::Event::MouseMoved>()) {
							inventoryUI.mouseMove(*event->getIf<sf::Event::MouseMoved>());
						}

						if (event->is<sf::Event::MouseButtonPressed>()) {

							if (event->getIf<sf::Event::MouseButtonPressed>()->button == sf::Mouse::Button::Left) {
								inventoryUI.mouseClick(*event->getIf<sf::Event::MouseButtonPressed>(), inventory);
							}
						}
					}

					// Handle the additional menu shown after selecting an inventory item.
					if (inventoryItemOptions.getChoosingStatus()) {

						if (event->is<sf::Event::MouseMoved>()) {
							inventoryItemOptions.mouseMove(*event->getIf<sf::Event::MouseMoved>());
						}

						if (event->is<sf::Event::MouseButtonPressed>()) {

							if (event->getIf<sf::Event::MouseButtonPressed>()->button == sf::Mouse::Button::Left) {
								inventoryItemOptions.mouseClick(*event->getIf<sf::Event::MouseButtonPressed>(), player, inventory);
							}
						}
					}
				}


				// =========================
				// Cave input
				// =========================

				if (currentGameState == GameState::cave) {

					// Pass mouse clicks to the player's attack logic.
					if (event->is<sf::Event::MouseButtonPressed>()) {
						player.attack(*event->getIf<sf::Event::MouseButtonPressed>(), inventory, cave.getEnemies(),
							projectiles, window.mapPixelToCoords(event->getIf<sf::Event::MouseButtonPressed>()->position));
					}

					// Dash with Left Shift.
					if (event->is<sf::Event::KeyPressed>()) {

						if (event->getIf<sf::Event::KeyPressed>()->scancode == sf::Keyboard::Scancode::LShift) {
							player.dash();
						}
					}
				}
			}
		}



		// Clear the previous frame before drawing the next one.
		window.clear(sf::Color::Black);



		// =========================
		// Update and rendering
		// =========================

		switch (currentGameState) {

		case GameState::startScreen:
			startScreen.draw(window);
			break;

		case GameState::lobby: {
			player.movement();
			player.movementBounds();
			lobby.draw(window);
			player.draw(window);

			// Draw inventory and the item action menu when they are open.
			if (inventoryUI.getInventoryStatus()) {
				inventoryUI.draw(window, inventory);

				if (inventoryItemOptions.getChoosingStatus()) {
					inventoryItemOptions.draw(window);
				}
			}

			// Show interaction UI when the player is standing
			// inside an interactive lobby location.
			if (lobby.playerLocation(player) != LobbyLocation::Default) {

				if (lobby.playerLocation(player) == LobbyLocation::caveEntrance) {
					shop.interact(window, caveatFont);
				}

				else {

					if (!shop.getShoppingStatus()) {
						shop.interact(window, caveatFont);
					}

					else {
						shop.draw(window, lobby.getName(lobby.playerLocation(player)));
					}
				}
			}

			else {

				// Walking away from a shop automatically closes it.
				shop.setShoppingStatus(false);
			}

			hud.draw(window, player, inventory);
			break;
		}
		case GameState::cave: {

			// Player death also returns to the lobby.
			if (player.getHealth() == 0) {
				currentGameState = GameState::lobby;
				cave.clear();
				projectiles.clear();
				player.setHealth(50);

				if (player.getMana() < 50) {
					player.setMana(50);
				}
				player.resetPosition(window);
				break;
			}

			// Save the player's position before movement to allow collision rollback.
			sf::Vector2f oldPlayerPosition = player.getPosition();

			player.movement();
			player.movementBounds();

			// Update wave progression and spawn the next wave.
			cave.levelUpdate();

			// Finishing wave 10 returns the player to the lobby.
			if (cave.getCurrentWave() > 10) {
				currentGameState = GameState::lobby;
				cave.clear();
				projectiles.clear();
				player.resetPosition(window);
				break;
			}

			// Work directly with Cave's enemy vector instead of making a copy.
			auto& enemies = cave.getEnemies();

			// Check whether the player overlaps any enemy at the current position.
			auto playerCollides = [&]() {

				for (const auto& enemy : enemies) {

					if (player.getGlobalBounds().findIntersection(
						enemy->getGlobalBounds()
					)) {
						return true;
					}
				}

				return false;
				};

			sf::Vector2f newPlayerPosition = player.getPosition();

			// Resolve player collision separately on each axis.
			// Keep horizontal movement whenever it is not blocked.
			player.setPosition({
				newPlayerPosition.x,
				oldPlayerPosition.y
				});

			if (playerCollides()) {
				player.setPosition(oldPlayerPosition);
			}

			// Keep vertical movement whenever it is not blocked.
			sf::Vector2f resolvedPosition = player.getPosition();

			player.setPosition({
				resolvedPosition.x,
				newPlayerPosition.y
				});

			if (playerCollides()) {
				player.setPosition(resolvedPosition);
			}

			cave.draw(window);

			int numberOfEnemies = enemies.size();

			// Attack positions reserved during the current frame.
			std::vector<sf::FloatRect> reservedAttackPositions;

			// =========================
			// Enemy movement and collision handling
			// =========================

			if (numberOfEnemies > 0) {
				sf::Vector2f playerPos = player.getPosition();

				// Build an undirected graph of current enemy collisions.
				// collisionList[i] stores the indexes of enemies
				// whose bounds overlap enemy i.
				std::vector<std::vector<int>> collisionList(numberOfEnemies);

				// Check every unique pair once.
				// Starting j at i + 1 avoids comparing an enemy with itself
				// and avoids checking the same pair twice.
				for (int i = 0; i < numberOfEnemies; i++)
				{

					for (int j = i + 1; j < numberOfEnemies; j++)
					{

						if (enemies[i]->getGlobalBounds().findIntersection(enemies[j]->getGlobalBounds()))
						{
							collisionList[i].push_back(j);
							collisionList[j].push_back(i);
						}
					}
				}

				// Find connected groups of enemies.
				// Enemies belong to the same group when they are connected
				// directly or indirectly through collisions.
				std::vector<int> groupId(numberOfEnemies, -1);
				int groupCount = 0;

				for (int i = 0; i < numberOfEnemies; i++)
				{
					if (groupId[i] == -1) {

						// Use an explicit stack to traverse
						// the connected collision graph.
						// It is baically a depth-first search without recursion.
						std::vector<int> stack;
						stack.push_back(i);
						groupId[i] = groupCount;

						while (!stack.empty())
						{
							int n = stack.back();
							stack.pop_back();

							for (int a : collisionList[n])
							{

								if (groupId[a] == -1)
								{
									groupId[a] = groupCount;
									stack.push_back(a);
								}
							}
						}

						++groupCount;
					}
				}

				// Convert the group IDs into vectors containing
				// the enemy indexes belonging to each group.
				std::vector<std::vector<int>> groups(groupCount);

				for (int i = 0; i < numberOfEnemies; ++i)
				{
					groups[groupId[i]].push_back(i);
				}

				// Store group indexes separately so they can be sorted
				// without changing the groups themselves.
				std::vector<int> groupOrder(groupCount);

				for (int g = 0; g < groupCount; ++g)
				{
					groupOrder[g] = g;
				}

				// Calculate straight-line distance between two positions.
				auto distanceToPlayer = [](sf::Vector2f a, sf::Vector2f b) {
					return std::sqrt(std::pow(b.x - a.x, 2) + std::pow(b.y - a.y, 2));
					};

				// Process groups closest to the player first.
				// The distance of a group is determined by its closest enemy.
				std::ranges::sort(groupOrder, [&](int g1, int g2) {
					float best1 = std::numeric_limits<float>::max();
					float best2 = std::numeric_limits<float>::max();

					for (int g : groups[g1])
					{
						float d = distanceToPlayer(enemies[g]->getPosition(), playerPos);
						if (d < best1) best1 = d;
					}

					for (int g : groups[g2])
					{
						float d = distanceToPlayer(enemies[g]->getPosition(), playerPos);
						if (d < best2) best2 = d;
					}

					return best1 < best2;
					});

				for (int g : groupOrder)
				{

					// Process enemies within each collision group from nearest to farthest.
					// Randomize the processing order when enemies are equally distant.
					static std::mt19937 rng{ std::random_device{}() };

					std::shuffle(groups[g].begin(), groups[g].end(), rng);

					std::ranges::stable_sort(groups[g], [&](int a, int b) {
						float da = distanceToPlayer(enemies[a]->getPosition(), playerPos);
						float db = distanceToPlayer(enemies[b]->getPosition(), playerPos);

						return da < db;
						});

					for (int i = 0; i < groups[g].size(); i++)
					{
						int j = groups[g][i];
						auto& enemy = enemies[j];

						// Save the enemy's position before movement.
						sf::Vector2f oldPosition = enemy->getPosition();

						// Check whether the enemy overlaps the player or another enemy.
						auto isBlocked = [&]() {

							if (enemy->getGlobalBounds().findIntersection(
								player.getGlobalBounds()
							)) {
								return true;
							}

							for (int k = 0; k < numberOfEnemies; ++k) {

								if (k == j) {
									continue;
								}

								if (enemy->getGlobalBounds().findIntersection(
									enemies[k]->getGlobalBounds()
								)) {
									return true;
								}
							}

							return false;
							};


						// Move towards a target without overshooting it.
						auto moveTowards = [&](sf::Vector2f target) {

							sf::Vector2f direction = target - oldPosition;

							float length = std::sqrt(
								direction.x * direction.x +
								direction.y * direction.y
							);

							if (length > 0.f) {

								float step = std::min(
									static_cast<float>(enemy->getSpeed()),
									length
								);

								enemy->setPosition(
									step >= length
									? target
									: oldPosition + direction / length * step
								);
							}

							if (isBlocked()) {

								enemy->setPosition(oldPosition);
								return false;
							}

							return true;
							};


						// Stop and attack when the player is within range.
						if (enemy->isInAttackRange(player)) {

							enemy->setAvoidingObstacle(false);
						}

						else {

							sf::FloatRect bounds = enemy->getGlobalBounds();
							sf::FloatRect playerBounds = player.getGlobalBounds();

							sf::Vector2f centerOffset =
								bounds.position + bounds.size / 2.f - oldPosition;

							sf::Vector2f aimCenter =
								playerBounds.position + playerBounds.size / 2.f - centerOffset;


							// Check whether the complete path is free of obstacles.
							auto pathClear = [&](sf::Vector2f from, sf::Vector2f target) {

								sf::Vector2f offset = bounds.position - oldPosition;
								sf::Vector2f delta = target - from;

								auto intersectsPath = [&](sf::FloatRect obstacle) {

									float enter = 0.f;
									float exit = 1.f;

									auto clipAxis = [&](float p, float d, float low, float high) {

										if (d == 0.f) {
											return p > low && p < high;
										}

										float first = (low - p) / d;
										float last = (high - p) / d;

										if (first > last) {
											std::swap(first, last);
										}

										enter = std::max(enter, first);
										exit = std::min(exit, last);

										return enter < exit;
										};

									return clipAxis(
										from.x, delta.x,
										obstacle.position.x - offset.x - bounds.size.x,
										obstacle.position.x + obstacle.size.x - offset.x
									)
										&& clipAxis(
											from.y, delta.y,
											obstacle.position.y - offset.y - bounds.size.y,
											obstacle.position.y + obstacle.size.y - offset.y
										);
									};

								if (intersectsPath(playerBounds)) {
									return false;
								}

								for (int k = 0; k < numberOfEnemies; ++k) {

									if (k != j && intersectsPath(enemies[k]->getGlobalBounds())) {
										return false;
									}
								}

								return true;
								};


							// Check whether the enemy fits at the specified position.
							auto isFreePosition = [&](sf::Vector2f position) {

								sf::FloatRect targetBounds = bounds;

								targetBounds.position += position - oldPosition;

								// Check map boundaries.
								if (
									targetBounds.position.x < 0.f ||
									targetBounds.position.y < 0.f ||
									targetBounds.position.x + targetBounds.size.x > 2880.f ||
									targetBounds.position.y + targetBounds.size.y > 1920.f
									) {

									return false;
								}

								// Check collision with the player.
								if (targetBounds.findIntersection(playerBounds)) {

									return false;
								}

								// Check collision with other enemies.
								for (int k = 0; k < numberOfEnemies; ++k) {

									if (k == j) {
										continue;
									}

									if (targetBounds.findIntersection(
										enemies[k]->getGlobalBounds()
									)) {

										return false;
									}
								}

								return true;
								};


							// Store available attack positions.
							std::vector<sf::Vector2f> attackPositions;

							float attackDistanceX =
								(bounds.size.x + playerBounds.size.x) / 2.f + 5.f;

							float attackDistanceY =
								(bounds.size.y + playerBounds.size.y) / 2.f + 5.f;


							// Add a position only if it is free and not reserved.
							auto addAttackPosition = [&](sf::Vector2f position) {

								if (!isFreePosition(position)) {
									return;
								}

								sf::FloatRect targetBounds = bounds;

								targetBounds.position += position - oldPosition;

								for (const auto& reserved : reservedAttackPositions) {

									if (targetBounds.findIntersection(reserved)) {
										return;
									}
								}

								attackPositions.push_back(position);
								};


							// Reserve the selected attack destination.
							auto reservePosition = [&](sf::Vector2f position) {

								sf::FloatRect targetBounds = bounds;

								targetBounds.position += position - oldPosition;

								reservedAttackPositions.push_back(targetBounds);
								};



							// Generate available positions around the player.
							auto generatePositions = [&](float distanceX, float distanceY) {

								attackPositions.clear();

								// Generate positions along the horizontal edges.
								int horizontalSteps = std::max(
									1,
									static_cast<int>(std::ceil(2.f * distanceX / 16.f))
								);

								for (int i = 0; i <= horizontalSteps; ++i) {

									float x = -distanceX +
										2.f * distanceX * i / horizontalSteps;

									addAttackPosition({
										aimCenter.x + x,
										aimCenter.y - distanceY
										});

									addAttackPosition({
										aimCenter.x + x,
										aimCenter.y + distanceY
										});
								}


								// Generate positions along the vertical edges.
								int verticalSteps = std::max(
									1,
									static_cast<int>(std::ceil(2.f * distanceY / 16.f))
								);

								for (int i = 1; i < verticalSteps; ++i) {

									float y = -distanceY +
										2.f * distanceY * i / verticalSteps;

									addAttackPosition({
										aimCenter.x - distanceX,
										aimCenter.y + y
										});

									addAttackPosition({
										aimCenter.x + distanceX,
										aimCenter.y + y
										});
								}


								// Sort positions from nearest to farthest.
								std::ranges::sort(attackPositions,
									[&](sf::Vector2f a, sf::Vector2f b) {

										return distanceToPlayer(oldPosition, a) <
											distanceToPlayer(oldPosition, b);
									});
								};



							// Try to reach one of the available positions.
							auto tryMoveToPositions = [&]() -> bool {

								enemy->setAvoidingObstacle(false);

								if (attackPositions.empty()) {
									return false;
								}


								// Move directly if the nearest position is reachable.
								if (pathClear(oldPosition, attackPositions.front())) {

									if (moveTowards(attackPositions.front())) {

										reservePosition(attackPositions.front());

										return true;
									}

									return false;
								}


								// Otherwise find a route using Dijkstra.
								std::vector<sf::Vector2f> points;

								// Starting position.
								points.push_back(oldPosition);

								// All available attack destinations.
								for (sf::Vector2f position : attackPositions) {

									points.push_back(position);
								}

								int goalCount = static_cast<int>(attackPositions.size());

								sf::Vector2f offset = bounds.position - oldPosition;

								const float margin = 2.f;


								// Generate waypoints around other enemies.
								for (int k = 0; k < numberOfEnemies; ++k) {

									if (k == j) {
										continue;
									}

									sf::FloatRect obstacle = enemies[k]->getGlobalBounds();

									float left =
										obstacle.position.x - offset.x - bounds.size.x - margin;

									float right =
										obstacle.position.x + obstacle.size.x - offset.x + margin;

									float top =
										obstacle.position.y - offset.y - bounds.size.y - margin;

									float bottom =
										obstacle.position.y + obstacle.size.y - offset.y + margin;


									for (sf::Vector2f point : {
										sf::Vector2f{ left, top },
											sf::Vector2f{ right, top },
											sf::Vector2f{ left, bottom },
											sf::Vector2f{ right, bottom }
									}) {

										if (isFreePosition(point)) {

											points.push_back(point);
										}
									}
								}


								// Dijkstra: find the shortest route to any attack destination.
								int pointCount = static_cast<int>(points.size());

								const float infinity = std::numeric_limits<float>::max();

								std::vector<float> distances(pointCount, infinity);
								std::vector<bool> visited(pointCount, false);
								std::vector<int> firstWaypoint(pointCount, -1);

								distances[0] = 0.f;

								int bestWaypoint = -1;
								int bestGoal = -1;


								for (int iteration = 0; iteration < pointCount; ++iteration) {

									int current = -1;

									for (int p = 0; p < pointCount; ++p) {

										if (!visited[p] && distances[p] < infinity) {

											if (current == -1 || distances[p] < distances[current]) {

												current = p;
											}
										}
									}

									if (current == -1) {
										break;
									}

									visited[current] = true;


									// The first reached attack destination has the shortest route.
									if (current >= 1 && current <= goalCount) {

										bestWaypoint = firstWaypoint[current];
										bestGoal = current;

										break;
									}


									for (int next = 1; next < pointCount; ++next) {

										if (visited[next]) {
											continue;
										}

										if (!pathClear(points[current], points[next])) {
											continue;
										}

										float newDistance =
											distances[current] +
											distanceToPlayer(points[current], points[next]);

										if (newDistance < distances[next]) {

											distances[next] = newDistance;

											firstWaypoint[next] =
												current == 0 ? next : firstWaypoint[current];
										}
									}
								}


								// Move towards the selected destination.
								if (bestWaypoint != -1 && bestGoal != -1) {

									if (moveTowards(points[bestWaypoint])) {

										reservePosition(points[bestGoal]);

										return true;
									}
								}

								return false;
								};


							// First ring: positions within attack range.
							generatePositions(attackDistanceX, attackDistanceY);


							// Second ring: approach positions if attacking is impossible.
							if (!tryMoveToPositions()) {

								float maxWidth = bounds.size.x;
								float maxHeight = bounds.size.y;


								// Calculate enough space for enemies of different sizes.
								for (const auto& otherEnemy : enemies) {

									sf::FloatRect otherBounds =
										otherEnemy->getGlobalBounds();

									maxWidth = std::max(maxWidth, otherBounds.size.x);
									maxHeight = std::max(maxHeight, otherBounds.size.y);
								}

								float fallbackDistanceX =
									attackDistanceX + maxWidth + 10.f;

								float fallbackDistanceY =
									attackDistanceY + maxHeight + 10.f;


								// Only approach the second ring when outside it.
								if (
									std::abs(oldPosition.x - aimCenter.x) > fallbackDistanceX + 1.f ||
									std::abs(oldPosition.y - aimCenter.y) > fallbackDistanceY + 1.f
									) {

									generatePositions(fallbackDistanceX, fallbackDistanceY);

									float currentDistance =
										distanceToPlayer(oldPosition, aimCenter);


									// Do not select destinations farther away from the player.
									std::erase_if(attackPositions, [&](sf::Vector2f position) {

										return distanceToPlayer(position, aimCenter) >=
											currentDistance - 1.f;
										});

									tryMoveToPositions();
								}
							}
						}


						// Update animation using the final accepted position.
						enemy->updateMovementAnimation(oldPosition);

						// Attack independently of movement and obstacle avoidance.
						enemy->attack(player);
						enemy->draw(window);
					}
				}
			}



			// =========================
			// Projectile handling
			// =========================

			// The index is incremented manually because projectiles
			// can be erased from the vector inside the loop.
			for (int i = 0; i < projectiles.size();) {
				projectiles[i].update(deltaTime);

				bool removeProjectile = false;

				// Check whether the current projectile hit an enemy.
				for (std::size_t j = 0; j < enemies.size(); ++j) {

					if (projectiles[i].getGlobalBounds().findIntersection(enemies[j]->getGlobalBounds()))
					{
						enemies[j]->takeDamage(projectiles[i].getDamage());

						// A projectile disappears after hitting an enemy.
						removeProjectile = true;

						if (enemies[j]->isDead()) {

							// Reward depends on the defeated enemy type.
							switch (enemies[j]->getType()) {

							case EnemyType::NORMAL:
								inventory.setPlayerGold(4, '+');
								break;

							case EnemyType::QUICK:
								inventory.setPlayerGold(2, '+');
								break;

							case EnemyType::TANK:
								inventory.setPlayerGold(8, '+');
								break;

							case EnemyType::BOSS:
								inventory.setPlayerGold(25, '+');
								break;
							}

							// Restore mana after killing an enemy.
							player.restoreMana(5);

							// Remove the defeated enemy from the cave.
							enemies.erase(enemies.begin() + j);
						}

						// One projectile can only hit one enemy.
						break;
					}
				}

				sf::Vector2f projectilePosition =
					projectiles[i].getPosition();

				// Remove projectiles that leave the playable area.
				if (projectilePosition.x < 0 || projectilePosition.x > 2880 || projectilePosition.y < 0 || projectilePosition.y > 1920) {
					removeProjectile = true;
				}

				if (removeProjectile) {

					// Do not increment i after erase().
					// The next projectile shifts into the current index.
					projectiles.erase(projectiles.begin() + i);
				}
				else {
					projectiles[i].draw(window);
					++i;
				}
			}

			player.draw(window);
			hud.draw(window, player, inventory);
			break;
		}

		case GameState::paused:
			pauseMenu.draw(window);
			break;

		default:
			throw std::exception("Invalid game state");
		}

		// Display the completed frame.
		window.display();
	}
}
